"""Lanzador grafico para los proyectos de vision por computadora.

Uso:
    python launcher.py

Antes de lanzar un proyecto hay que compilarlo (boton "Compilar todo" o
`cmake -B build` + `cmake --build build --config Release` en esta carpeta).
"""

import os
import queue
import subprocess
import sys
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

ROOT = Path(__file__).resolve().parent
BUILD_DIR = ROOT / "build"
IMAGE_TYPES = [("Imagenes", "*.png *.jpg *.jpeg *.bmp *.tif *.tiff *.gif"), ("Todos", "*.*")]

# Cada proyecto: carpeta (= nombre del target en CMake), titulo, descripcion y
# argumentos. Cada argumento es (etiqueta, tipo, valor por defecto relativo a la carpeta).
PROJECTS = [
    {
        "dir": "HoG_people_detection",
        "title": "Deteccion de personas (HoG)",
        "desc": "Detecta y sigue a la persona mas cercana a la webcam con HoG + SVM.",
        "hint": "Usa la webcam. Presiona ESC para salir.",
        "args": [],
    },
    {
        "dir": "LBP_pattern_tracking",
        "title": "Seguimiento de texturas (LBP)",
        "desc": "Selecciona una textura en la imagen de la webcam y la sigue usando histogramas LBP.",
        "hint": "Usa la webcam. Arrastra un rectangulo, presiona ENTER para confirmar y ESC para salir.",
        "args": [],
    },
    {
        "dir": "skin_segmentation",
        "title": "Segmentacion de piel",
        "desc": "Detecta las regiones de piel en la webcam y las resalta con pseudocolor.",
        "hint": "Usa la webcam. Presiona ESC para salir.",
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
    """
    {
        "dir": "fourier_based_classifier",
        "title": "Caracteristicas de Fourier",
        "desc": "Extrae caracteristicas de Fourier de cada ventana de las texturas y las guarda en un CSV.",
        "hint": "Escribe el resultado en el CSV indicado; el avance se muestra abajo.",
        "args": [("Carpeta de imagenes", "dir", "brodatz"), ("CSV de salida", "save", "features.csv")],
    },
    """
]


def find_executable(target):
    """Busca el .exe compilado por el CMake raiz (Release primero, luego Debug)."""
    exe = target + (".exe" if os.name == "nt" else "")
    for sub in ("Release", "RelWithDebInfo", "Debug", "MinSizeRel", ""):
        candidate = BUILD_DIR / "bin" / sub / exe
        if candidate.is_file():
            return candidate
    return None


class Launcher(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Proyectos de Vision por Computadora")
        self.geometry("880x600")
        self.minsize(720, 480)

        self.process = None
        self.output = queue.Queue()
        self.arg_vars = []

        self._build_ui()
        self.project_list.selection_set(0)
        self._on_select()
        self.after(100, self._drain_output)
        self.protocol("WM_DELETE_WINDOW", self._on_close)

    # ---------- Interfaz ----------
    def _build_ui(self):
        style = ttk.Style(self)
        if "vista" in style.theme_names():
            style.theme_use("vista")
        style.configure("Title.TLabel", font=("Segoe UI", 14, "bold"))
        style.configure("Hint.TLabel", foreground="#555555")

        paned = ttk.PanedWindow(self, orient=tk.VERTICAL)
        paned.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)

        top = ttk.Frame(paned)
        paned.add(top, weight=3)

        # Lista de proyectos
        left = ttk.Frame(top)
        left.pack(side=tk.LEFT, fill=tk.Y)
        ttk.Label(left, text="Proyectos").pack(anchor=tk.W)
        self.project_list = tk.Listbox(left, width=34, activestyle="none",
                                       font=("Segoe UI", 10), exportselection=False)
        for p in PROJECTS:
            self.project_list.insert(tk.END, p["title"])
        self.project_list.pack(fill=tk.Y, expand=True, pady=(4, 6))
        self.project_list.bind("<<ListboxSelect>>", self._on_select)
        self.project_list.bind("<Double-Button-1>", lambda e: self._run())
        ttk.Button(left, text="Compilar todo", command=self._build).pack(fill=tk.X)

        # Detalle del proyecto seleccionado
        self.detail = ttk.Frame(top, padding=(16, 0, 0, 0))
        self.detail.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)
        self.title_label = ttk.Label(self.detail, style="Title.TLabel")
        self.title_label.pack(anchor=tk.W)
        self.desc_label = ttk.Label(self.detail, wraplength=480, justify=tk.LEFT)
        self.desc_label.pack(anchor=tk.W, pady=(6, 2))
        self.hint_label = ttk.Label(self.detail, style="Hint.TLabel", wraplength=480, justify=tk.LEFT)
        self.hint_label.pack(anchor=tk.W, pady=(0, 10))
        self.args_frame = ttk.Frame(self.detail)
        self.args_frame.pack(fill=tk.X)
        self.status_label = ttk.Label(self.detail, style="Hint.TLabel")
        self.status_label.pack(anchor=tk.W, pady=(10, 4))

        buttons = ttk.Frame(self.detail)
        buttons.pack(anchor=tk.W)
        self.run_button = ttk.Button(buttons, text="Ejecutar", command=self._run)
        self.run_button.pack(side=tk.LEFT)
        self.stop_button = ttk.Button(buttons, text="Detener", command=self._stop, state=tk.DISABLED)
        self.stop_button.pack(side=tk.LEFT, padx=6)

        # Salida de consola
        bottom = ttk.Frame(paned)
        paned.add(bottom, weight=2)
        ttk.Label(bottom, text="Salida").pack(anchor=tk.W)
        self.log = tk.Text(bottom, height=10, state=tk.DISABLED, font=("Consolas", 9),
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
        self.title_label.configure(text=project["title"])
        self.desc_label.configure(text=project["desc"])
        self.hint_label.configure(text=project["hint"])

        for child in self.args_frame.winfo_children():
            child.destroy()
        self.arg_vars = []
        for row, (label, kind, default) in enumerate(project["args"]):
            var = tk.StringVar(value=str(ROOT / project["dir"] / default))
            ttk.Label(self.args_frame, text=label + ":").grid(row=row, column=0, sticky=tk.W, pady=3)
            ttk.Entry(self.args_frame, textvariable=var).grid(row=row, column=1, sticky=tk.EW, padx=6)
            ttk.Button(self.args_frame, text="...", width=3,
                       command=lambda v=var, k=kind: self._browse(v, k)).grid(row=row, column=2)
            self.arg_vars.append(var)
        self.args_frame.columnconfigure(1, weight=1)
        self._refresh_status()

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
