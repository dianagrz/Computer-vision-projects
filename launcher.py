"""Lanzador grafico para los proyectos de vision por computadora.

Uso:
    python launcher.py

Antes de lanzar un proyecto hay que compilarlo (boton "Compilar todo" o
`cmake -B build` + `cmake --build build --config Release` en esta carpeta).

La informacion de cada proyecto se lee de <carpeta>/INFO.md (Markdown sencillo:
titulos, listas, **negritas**, *cursivas*, `codigo`, enlaces e imagenes).
Las imagenes PNG/GIF se muestran siempre; JPG y otros formatos requieren Pillow
(`pip install pillow`).
"""

import math
import os
import queue
import re
import subprocess
import sys
import threading
import tkinter as tk
import webbrowser
from pathlib import Path
from tkinter import filedialog, font as tkfont, messagebox, ttk

try:
    from PIL import Image, ImageTk  # opcional: permite mostrar JPG y escalar con calidad
except ImportError:
    Image = None

ROOT = Path(__file__).resolve().parent
BUILD_DIR = ROOT / "build"
INFO_FILE = "INFO.md"
IMAGE_TYPES = [("Imagenes", "*.png *.jpg *.jpeg *.bmp *.tif *.tiff *.gif"), ("Todos", "*.*")]

# Cada proyecto: carpeta (= nombre del target en CMake), titulo, descripcion corta,
# indicaciones de uso y argumentos. Cada argumento es
# (etiqueta, tipo, valor por defecto relativo a la carpeta).
# Agregar "visible": False a un proyecto lo oculta del lanzador sin borrarlo.
ALL_PROJECTS = [
    {
        "dir": "HoG_people_detection",
        "title": "Deteccion de personas (HoG)",
        "desc": "Detecta y sigue a la persona mas cercana a la webcam con HoG + SVM.",
        "hint": "Usa la webcam. ESC o la X cierran la ventana.",
        "args": [],
    },
    {
        "dir": "LBP_pattern_tracking",
        "title": "Seguimiento de texturas (LBP)",
        "desc": "Selecciona una textura en la imagen de la webcam y la sigue usando histogramas LBP.",
        "hint": "Usa la webcam. Arrastra el raton sobre la textura para seleccionarla. ESC o la X cierran la ventana.",
        "args": [],
    },
    {
        "dir": "skin_segmentation",
        "title": "Segmentacion de piel",
        "desc": "Detecta las regiones de piel en la webcam y las resalta con pseudocolor.",
        "hint": "Usa la webcam. ESC o la X cierran la ventana.",
        "args": [],
    },
    {
        "dir": "skeleton_segmentation",
        "title": "Segmentacion y esqueleto",
        "desc": "Segmenta una imagen, aplica apertura y cierre morfologicos y obtiene su esqueleto.",
        "hint": "Presiona cualquier tecla en una ventana de imagen para cerrar.",
        "args": [("Imagen", "file", "gato.jpeg")],
    },
    {
        "dir": "reinhard_color_transfer",
        "title": "Transferencia de color (Reinhard)",
        "desc": "Transfiere la paleta de colores de una imagen de referencia a otra imagen.",
        "hint": "Presiona cualquier tecla en la ventana de imagen para cerrar.",
        "args": [("Imagen", "file", "image.png"), ("Referencia", "file", "referencia.png")],
    },
    {
        "dir": "fourier_based_classifier",
        "title": "Caracteristicas de Fourier",
        "desc": "Extrae caracteristicas de Fourier de cada ventana de las texturas y las guarda en un CSV.",
        "hint": "Escribe el resultado en el CSV indicado; el avance se muestra abajo.",
        "args": [("Carpeta de imagenes", "dir", "brodatz"), ("CSV de salida", "save", "features.csv")],
    },
]
PROJECTS = [p for p in ALL_PROJECTS if p.get("visible", True)]



def find_executable(target):
    """Busca el .exe compilado por el CMake raiz (Release primero, luego Debug)."""
    exe = target + (".exe" if os.name == "nt" else "")
    for sub in ("Release", "RelWithDebInfo", "Debug", "MinSizeRel", ""):
        candidate = BUILD_DIR / "bin" / sub / exe
        if candidate.is_file():
            return candidate
    return None


class MarkdownView(ttk.Frame):
    """Visor de solo lectura para un subconjunto de Markdown."""

    INLINE = re.compile(r"(\*\*[^*]+\*\*|`[^`]+`|\[[^\]]+\]\([^)]+\)"
                        r"|(?<!\w)\*[^*\s][^*]*\*(?!\w)|(?<!\w)_[^_\s][^_]*_(?!\w))")
    IMAGE = re.compile(r"^!\[([^\]]*)\]\(([^)]+)\)$")
    BULLET = re.compile(r"^(\s*)[-*+]\s+(.*)")
    NUMBERED = re.compile(r"^(\s*)(\d+)[.)]\s+(.*)")

    def __init__(self, master):
        super().__init__(master)
        base = tkfont.nametofont("TkDefaultFont").actual("family")
        self.text = tk.Text(self, wrap=tk.WORD, relief=tk.FLAT, padx=18, pady=14,
                            background="#ffffff", foreground="#1f2328", cursor="arrow",
                            font=(base, 10), spacing1=2, spacing3=2, highlightthickness=0)
        scroll = ttk.Scrollbar(self, command=self.text.yview)
        self.text.configure(yscrollcommand=scroll.set, state=tk.DISABLED)
        scroll.pack(side=tk.RIGHT, fill=tk.Y)
        self.text.pack(fill=tk.BOTH, expand=True)

        t = self.text
        t.tag_configure("h1", font=(base, 18, "bold"), spacing1=4, spacing3=8)
        t.tag_configure("h2", font=(base, 13, "bold"), foreground="#0b5394", spacing1=14, spacing3=4)
        t.tag_configure("h3", font=(base, 11, "bold"), spacing1=10, spacing3=2)
        t.tag_configure("bold", font=(base, 10, "bold"))
        t.tag_configure("italic", font=(base, 10, "italic"))
        t.tag_configure("code", font=("Consolas", 10), background="#eff1f3")
        t.tag_configure("codeblock", font=("Consolas", 9), background="#f6f8fa",
                        lmargin1=14, lmargin2=14, rmargin=14)
        t.tag_configure("quote", foreground="#57606a", lmargin1=16, lmargin2=16,
                        font=(base, 10, "italic"))
        t.tag_configure("list", lmargin1=12, lmargin2=30)
        t.tag_configure("list2", lmargin1=30, lmargin2=48)
        t.tag_configure("link", foreground="#0969da", underline=True)
        t.tag_configure("muted", foreground="#8c959f")
        t.tag_configure("center", justify=tk.CENTER)
        t.tag_bind("link", "<Enter>", lambda e: t.configure(cursor="hand2"))
        t.tag_bind("link", "<Leave>", lambda e: t.configure(cursor="arrow"))
        self._images = []   # referencias para que Tk no libere las imagenes
        self._photo_cache = {}  # (ruta, fecha, ancho, alto) -> imagen ya escalada
        self._embedded = []     # marcos con filas de imagenes insertados en el texto
        self._links = 0

    # ---- API ----
    def show(self, markdown, base_dir):
        self.base_dir = Path(base_dir)
        self._images.clear()
        for frame in self._embedded:
            frame.destroy()
        self._embedded.clear()
        t = self.text
        t.configure(state=tk.NORMAL)
        t.delete("1.0", tk.END)
        self._render(markdown)
        t.configure(state=tk.DISABLED)
        t.yview_moveto(0)

    # ---- Render ----
    def _render(self, markdown):
        markdown = re.sub(r"<!--.*?-->", "", markdown, flags=re.S)
        paragraph = []
        in_code = False

        def flush():
            if paragraph:
                self._inline(" ".join(paragraph), ())
                self.text.insert(tk.END, "\n\n")
                paragraph.clear()

        lines = markdown.splitlines()
        i = 0
        while i < len(lines):
            raw = lines[i]
            i += 1
            line = raw.rstrip()
            lowered = line.strip().lower()
            # Bloque HTML con imagenes: <table>...</table> o lineas con <img> / <p>
            if not in_code and (lowered.startswith("<table") or lowered.startswith("<img")
                                or (lowered.startswith("<p") and
                                    ("<img" in lowered or (i < len(lines) and "<img" in lines[i].lower())))):
                flush()
                block = [line]
                if lowered.startswith("<table"):
                    while "</table>" not in block[-1].lower() and i < len(lines):
                        block.append(lines[i])
                        i += 1
                else:
                    while i < len(lines) and lines[i].strip():
                        block.append(lines[i])
                        i += 1
                self._html_images("\n".join(block))
                continue
            # Tabla Markdown: lineas consecutivas que empiezan con "|"
            if not in_code and lowered.startswith("|"):
                flush()
                block = [line]
                while i < len(lines) and lines[i].strip().startswith("|"):
                    block.append(lines[i])
                    i += 1
                self._table(block)
                continue
            if line.strip().startswith("```"):
                flush()
                in_code = not in_code
                if not in_code:
                    self.text.insert(tk.END, "\n")
                continue
            if in_code:
                self.text.insert(tk.END, raw + "\n", "codeblock")
                continue
            stripped = line.strip()
            if not stripped:
                flush()
                continue

            heading = re.match(r"^(#{1,3})\s+(.*)", stripped)
            image = self.IMAGE.match(stripped)
            bullet = self.BULLET.match(line)
            numbered = self.NUMBERED.match(line)

            if heading:
                flush()
                self._inline(heading.group(2), ("h%d" % len(heading.group(1)),))
                self.text.insert(tk.END, "\n")
            elif image:
                flush()
                self._image(image.group(2), image.group(1))
            elif re.fullmatch(r"(-{3,}|\*{3,}|_{3,})", stripped):
                flush()
                self.text.insert(tk.END, "─" * 40 + "\n", ("muted", "center"))
            elif bullet:
                flush()
                tag = "list2" if len(bullet.group(1)) >= 2 else "list"
                self.text.insert(tk.END, "•  ", tag)
                self._inline(bullet.group(2), (tag,))
                self.text.insert(tk.END, "\n", tag)
            elif numbered:
                flush()
                tag = "list2" if len(numbered.group(1)) >= 2 else "list"
                self.text.insert(tk.END, numbered.group(2) + ".  ", tag)
                self._inline(numbered.group(3), (tag,))
                self.text.insert(tk.END, "\n", tag)
            elif stripped.startswith(">"):
                flush()
                self._inline(stripped.lstrip("> "), ("quote",))
                self.text.insert(tk.END, "\n", "quote")
            else:
                paragraph.append(stripped)
        flush()

    def _inline(self, text, tags):
        for part in self.INLINE.split(text):
            if not part:
                continue
            if part.startswith("**") and part.endswith("**") and len(part) > 4:
                self.text.insert(tk.END, part[2:-2], tags + ("bold",))
            elif part.startswith("`") and part.endswith("`") and len(part) > 2:
                self.text.insert(tk.END, part[1:-1], tags + ("code",))
            elif part.startswith("[") and "](" in part and part.endswith(")"):
                label, url = part[1:-1].split("](", 1)
                self._links += 1
                tag = f"link{self._links}"
                self.text.tag_bind(tag, "<Button-1>", lambda e, u=url: self._open_link(u))
                self.text.insert(tk.END, label, tags + ("link", tag))
            elif len(part) > 2 and part[0] == part[-1] and part[0] in "*_":
                self.text.insert(tk.END, part[1:-1], tags + ("italic",))
            else:
                self.text.insert(tk.END, part, tags)

    def _open_link(self, url):
        path = (self.base_dir / url)
        if not re.match(r"^[a-z]+://", url) and path.exists():
            os.startfile(path) if os.name == "nt" else webbrowser.open(path.as_uri())
        else:
            webbrowser.open(url)

    def _table(self, block):
        """Tabla Markdown sencilla; la primera fila es el encabezado."""
        rows = []
        for line in block:
            cells = [c.strip() for c in line.strip().strip("|").split("|")]
            if all(re.fullmatch(r":?-{2,}:?", c) for c in cells if c):
                continue  # fila separadora |---|---|
            rows.append(cells)
        if not rows:
            return
        bg = self.text.cget("background")
        normal = self.text.cget("font")
        bold = self.text.tag_cget("bold", "font")
        table = tk.Frame(self.text, background="#d0d7de")  # el fondo hace de borde entre celdas
        for r, cells in enumerate(rows):
            for c, cell in enumerate(cells):
                strong = r == 0 or (cell.startswith("**") and cell.endswith("**"))
                text = re.sub(r"\*\*|`", "", cell)
                text = re.sub(r"(?<!\w)[*_]([^*_]+)[*_](?!\w)", r"\1", text)
                tk.Label(table, text=text, font=bold if strong else normal, anchor="w",
                         background="#f6f8fa" if r == 0 else bg, padx=8, pady=3
                         ).grid(row=r, column=c, sticky="nsew", padx=(0 if c else 1, 1),
                                pady=(0 if r else 1, 1))
        self._embedded.append(table)
        self.text.window_create(tk.END, window=table, padx=12, pady=4)
        self.text.insert(tk.END, "\n\n")

    # ---- Imagenes ----
    def _available_width(self):
        return max(self.text.winfo_width() - 60, 420)

    @staticmethod
    def _target_size(ow, oh, w, h, max_w, max_h):
        """Tamano final como en HTML: width/height fijos, o proporcional si falta uno.
        Sin medidas se encoge para caber en max_w x max_h. Nunca excede max_w."""
        if w and h:
            tw, th = w, h
        elif w:
            tw, th = w, oh * w / ow
        elif h:
            tw, th = ow * h / oh, h
        else:
            scale = min(1.0, max_w / ow, max_h / oh)
            tw, th = ow * scale, oh * scale
        if tw > max_w:
            th, tw = th * max_w / tw, max_w
        return max(1, round(tw)), max(1, round(th))

    def _load_photo(self, src, w=None, h=None, max_w=None, max_h=380):
        """Devuelve (imagen, None) o (None, motivo por el que no se pudo cargar)."""
        path = (self.base_dir / src).resolve() if src else None
        if path is None or not path.is_file():
            return None, "no encontrada"
        max_w = max_w or self._available_width()
        key = (str(path), path.stat().st_mtime, w, h, max_w, max_h)
        if key in self._photo_cache:
            return self._photo_cache[key], None
        try:
            if Image is not None:
                img = Image.open(path)
                size = self._target_size(img.width, img.height, w, h, max_w, max_h)
                photo = ImageTk.PhotoImage(img.convert("RGBA").resize(size, Image.LANCZOS))
            elif path.suffix.lower() in (".png", ".gif"):
                photo = tk.PhotoImage(file=str(path))
                tw, th = self._target_size(photo.width(), photo.height(), w, h, max_w, max_h)
                # Sin Pillow solo se puede reducir por factores enteros
                factor = max(1, math.ceil(max(photo.width() / tw, photo.height() / th)))
                if factor > 1:
                    photo = photo.subsample(factor)
            else:
                return None, "instala Pillow para ver este formato"
        except Exception:
            return None, "no se pudo abrir"
        self._photo_cache[key] = photo
        return photo, None

    def _html_images(self, block):
        """Muestra en una sola fila las <img> de un bloque HTML (tabla, <p> o lineas sueltas).
        En una tabla, el texto de cada celda se usa como pie de imagen."""
        cells = re.findall(r"<td\b([^>]*)>(.*?)</td>", block, flags=re.S | re.I)
        if not cells:
            cells = [("", img) for img in re.findall(r"<img\b[^>]*>", block, flags=re.I)]
        items = []
        # valign de la celda: como en HTML, por defecto la imagen se centra verticalmente
        sticky_for = {"top": "n", "bottom": "s", "middle": "", "center": ""}
        for td_attrs, cell in cells:
            valign = re.search(r'valign\s*=\s*"([^"]*)"', td_attrs, flags=re.I)
            sticky = sticky_for.get(valign.group(1).lower() if valign else "middle", "")
            tag = re.search(r"<img\b[^>]*>", cell, flags=re.I)
            if not tag:
                continue
            attrs = {k.lower(): v for k, v in re.findall(r'(\w+)\s*=\s*"([^"]*)"', tag.group(0))}
            caption = re.sub(r"<[^>]+>", " ", cell.replace(tag.group(0), ""))
            caption = re.sub(r"\s+", " ", caption).strip()

            def number(name):
                value = re.match(r"\d+", attrs.get(name, ""))
                return int(value.group(0)) if value else None
            items.append((attrs.get("src", ""), attrs.get("alt", ""), number("width"),
                          number("height"), caption, sticky))
        if not items:
            return

        bg = self.text.cget("background")
        row = tk.Frame(self.text, background=bg)
        cell_w = self._available_width() // len(items) - 12
        for col, (src, alt, w, h, caption, sticky) in enumerate(items):
            photo, reason = self._load_photo(src, w, h, max_w=cell_w)
            if photo is not None:
                self._images.append(photo)
                tk.Label(row, image=photo, background=bg).grid(row=0, column=col, padx=6, sticky=sticky)
            else:
                tk.Label(row, text=f"[{alt or src or 'imagen'}\n{reason}]", background="#f6f8fa",
                         foreground="#8c959f", width=max(10, (w or cell_w) // 8), height=6,
                         wraplength=max(80, (w or cell_w) - 10)).grid(row=0, column=col, padx=6,
                                                                      sticky=sticky)
            if caption:
                tk.Label(row, text=caption, background=bg, foreground="#57606a",
                         font=self.text.tag_cget("italic", "font"),
                         wraplength=max(80, w or cell_w)).grid(row=1, column=col, padx=6, pady=(2, 0))
        self._embedded.append(row)
        self.text.window_create(tk.END, window=row, pady=6)
        self.text.tag_add("center", "end-2c", "end-1c")
        self.text.insert(tk.END, "\n\n", "center")

    def _image(self, src, alt):
        photo, reason = self._load_photo(src)
        if photo is None:
            self.text.insert(tk.END, f"[Imagen: {alt or src} — {reason}]\n\n", ("muted", "center"))
            return
        self._images.append(photo)
        self.text.image_create(tk.END, image=photo, padx=4, pady=6)
        self.text.tag_add("center", "end-2c", "end-1c")
        self.text.insert(tk.END, "\n", "center")
        if alt:
            self.text.insert(tk.END, alt + "\n", ("muted", "center", "italic"))
        self.text.insert(tk.END, "\n")


class Launcher(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Proyectos de Vision por Computadora")
        self.geometry("1100x760")
        self.minsize(820, 560)

        self.process = None
        self.output = queue.Queue()
        self.arg_vars = []

        self._build_ui()
        self.project_list.selection_set(0)
        self.after_idle(self._on_select)  # tras dibujar, para conocer el ancho del visor
        self.after(100, self._drain_output)
        self.protocol("WM_DELETE_WINDOW", self._on_close)

    # ---------- Interfaz ----------
    def _build_ui(self):
        style = ttk.Style(self)
        if "vista" in style.theme_names():
            style.theme_use("vista")
        style.configure("Hint.TLabel", foreground="#555555")
        style.configure("Section.TLabel", font=("Segoe UI", 10, "bold"))

        paned = ttk.PanedWindow(self, orient=tk.VERTICAL)
        paned.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)

        top = ttk.Frame(paned)
        paned.add(top, weight=5)

        # Lista de proyectos
        left = ttk.Frame(top)
        left.pack(side=tk.LEFT, fill=tk.Y)
        ttk.Label(left, text="Proyectos", style="Section.TLabel").pack(anchor=tk.W)
        self.project_list = tk.Listbox(left, width=32, activestyle="none",
                                       font=("Segoe UI", 10), exportselection=False)
        for p in PROJECTS:
            self.project_list.insert(tk.END, p["title"])
        self.project_list.pack(fill=tk.Y, expand=True, pady=(4, 6))
        self.project_list.bind("<<ListboxSelect>>", self._on_select)
        self.project_list.bind("<Double-Button-1>", lambda e: self._run())
        ttk.Button(left, text="Compilar todo", command=self._build).pack(fill=tk.X)

        # Detalle: informacion arriba, controles de ejecucion abajo
        detail = ttk.Frame(top, padding=(12, 0, 0, 0))
        detail.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)

        info_bar = ttk.Frame(detail)
        info_bar.pack(fill=tk.X)
        ttk.Label(info_bar, text="Informacion del proyecto", style="Section.TLabel").pack(side=tk.LEFT)
        self.run_button = ttk.Button(info_bar, text="▶  Ejecutar proyecto", command=self._run)
        self.run_button.pack(side=tk.RIGHT)

        # Las opciones se empacan antes que el visor para que nunca se queden sin espacio
        run = ttk.LabelFrame(detail, text="Opciones de ejecucion", padding=8)
        run.pack(side=tk.BOTTOM, fill=tk.X)

        info_border = tk.Frame(detail, background="#d0d7de", padx=1, pady=1)
        info_border.pack(fill=tk.BOTH, expand=True, pady=(4, 8))
        self.info = MarkdownView(info_border)
        self.info.pack(fill=tk.BOTH, expand=True)
        self.hint_label = ttk.Label(run, style="Hint.TLabel", wraplength=640, justify=tk.LEFT)
        self.hint_label.pack(anchor=tk.W)
        self.args_frame = ttk.Frame(run)
        self.args_frame.pack(fill=tk.X, pady=(4, 0))
        controls = ttk.Frame(run)
        controls.pack(fill=tk.X, pady=(6, 0))
        self.stop_button = ttk.Button(controls, text="Detener", command=self._stop, state=tk.DISABLED)
        self.stop_button.pack(side=tk.LEFT)
        self.status_label = ttk.Label(controls, style="Hint.TLabel")
        self.status_label.pack(side=tk.LEFT, padx=6)

        # Salida de consola
        bottom = ttk.Frame(paned)
        paned.add(bottom, weight=1)
        ttk.Label(bottom, text="Salida", style="Section.TLabel").pack(anchor=tk.W)
        self.log = tk.Text(bottom, height=6, state=tk.DISABLED, font=("Consolas", 9),
                           background="#1e1e1e", foreground="#d4d4d4", insertbackground="#d4d4d4")
        scroll = ttk.Scrollbar(bottom, command=self.log.yview)
        self.log.configure(yscrollcommand=scroll.set)
        scroll.pack(side=tk.RIGHT, fill=tk.Y)
        self.log.pack(fill=tk.BOTH, expand=True)

    def _selected(self):
        sel = self.project_list.curselection()
        return PROJECTS[sel[0]] if sel else None

    def _on_select(self, _event=None):
        project = self._selected()
        if not project:
            return
        self.hint_label.configure(text=project["hint"])
        self._load_info()

        for child in self.args_frame.winfo_children():
            child.destroy()
        self.arg_vars = []
        for row, (label, kind, default) in enumerate(project["args"]):
            var = tk.StringVar(value=str(ROOT / project["dir"] / default))
            ttk.Label(self.args_frame, text=label + ":").grid(row=row, column=0, sticky=tk.W, pady=2)
            ttk.Entry(self.args_frame, textvariable=var).grid(row=row, column=1, sticky=tk.EW, padx=6)
            ttk.Button(self.args_frame, text="...", width=3,
                       command=lambda v=var, k=kind: self._browse(v, k)).grid(row=row, column=2)
            self.arg_vars.append(var)
        self.args_frame.columnconfigure(1, weight=1)
        self._refresh_status()

    # ---------- Informacion ----------
    def _info_path(self, project):
        return ROOT / project["dir"] / INFO_FILE

    def _load_info(self):
        project = self._selected()
        if not project:
            return
        path = self._info_path(project)
        if path.is_file():
            text = path.read_text(encoding="utf-8", errors="replace")
        else:
            text = f"# {project['title']}\n\n{project['desc']}\n"
        self.info.show(text, path.parent)

    def _refresh_status(self):
        project = self._selected()
        if not project:
            return
        exe = find_executable(project["dir"])
        if exe:
            self.status_label.configure(text=f"Ejecutable: {exe.relative_to(ROOT)}")
        else:
            self.status_label.configure(text="No compilado todavia: usa \"Compilar todo\".")

    def _browse(self, var, kind):
        current = Path(var.get())
        start = current if current.is_dir() else current.parent
        if kind == "file":
            path = filedialog.askopenfilename(initialdir=start, filetypes=IMAGE_TYPES)
        elif kind == "dir":
            path = filedialog.askdirectory(initialdir=start)
        else:
            path = filedialog.asksaveasfilename(initialdir=start, initialfile=current.name,
                                                defaultextension=".csv",
                                                filetypes=[("CSV", "*.csv"), ("Todos", "*.*")])
        if path:
            var.set(str(Path(path)))

    # ---------- Procesos ----------
    def _run(self):
        project = self._selected()
        if not project or self._busy():
            return
        exe = find_executable(project["dir"])
        if not exe:
            messagebox.showwarning("No compilado",
                                   "Este proyecto no esta compilado. Usa \"Compilar todo\" primero.")
            return
        args = [v.get().strip() for v in self.arg_vars]
        for (label, kind, _), value in zip(project["args"], args):
            if kind == "file" and not Path(value).is_file():
                messagebox.showerror("Archivo no encontrado", f"{label}: no existe\n{value}")
                return
            if kind == "dir" and not Path(value).is_dir():
                messagebox.showerror("Carpeta no encontrada", f"{label}: no existe\n{value}")
                return
        # Se ejecuta desde la carpeta del proyecto para que las rutas relativas funcionen
        self._start([str(exe), *args], cwd=ROOT / project["dir"], name=project["title"])

    def _build(self):
        if self._busy():
            return
        script = (f'cmake -B "{BUILD_DIR}" -S "{ROOT}" && '
                  f'cmake --build "{BUILD_DIR}" --config Release')
        self._start(script, cwd=ROOT, name="Compilacion", shell=True)

    def _busy(self):
        if self.process and self.process.poll() is None:
            messagebox.showinfo("En ejecucion", "Ya hay un proceso corriendo. Detenlo o espera a que termine.")
            return True
        return False

    def _start(self, cmd, cwd, name, shell=False):
        self._write(f"\n>>> {name}\n")
        flags = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0
        try:
            self.process = subprocess.Popen(
                cmd, cwd=cwd, shell=shell, creationflags=flags,
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                text=True, encoding="utf-8", errors="replace", bufsize=1,
            )
        except OSError as exc:
            self._write(f"No se pudo iniciar: {exc}\n")
            return
        self.run_button.configure(state=tk.DISABLED)
        self.stop_button.configure(state=tk.NORMAL)
        threading.Thread(target=self._pump, args=(self.process, name), daemon=True).start()

    def _pump(self, process, name):
        for line in process.stdout:
            self.output.put(line)
        code = process.wait()
        self.output.put(f"<<< {name} termino (codigo {code})\n")
        self.output.put(None)  # marca de fin

    def _drain_output(self):
        try:
            while True:
                item = self.output.get_nowait()
                if item is None:
                    self.run_button.configure(state=tk.NORMAL)
                    self.stop_button.configure(state=tk.DISABLED)
                    self._refresh_status()
                else:
                    self._write(item)
        except queue.Empty:
            pass
        self.after(100, self._drain_output)

    def _stop(self):
        if self.process and self.process.poll() is None:
            if os.name == "nt":
                # taskkill /T termina tambien los procesos hijos (p. ej. cmake -> msbuild)
                subprocess.run(["taskkill", "/F", "/T", "/PID", str(self.process.pid)],
                               capture_output=True, creationflags=subprocess.CREATE_NO_WINDOW)
            else:
                self.process.terminate()

    def _write(self, text):
        self.log.configure(state=tk.NORMAL)
        self.log.insert(tk.END, text)
        self.log.see(tk.END)
        self.log.configure(state=tk.DISABLED)

    def _on_close(self):
        self._stop()
        self.destroy()


if __name__ == "__main__":
    if sys.version_info < (3, 8):
        sys.exit("Se requiere Python 3.8 o superior")
    Launcher().mainloop()
