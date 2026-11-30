# Proyectos de Visión por Computadora

Este repositorio contiene algunas de las prácticas hechas para la materia 
de "Agentes Inteligentes". En particular, aplican conceptos de visión por
computadora implementados con apoyo de estructuras y métodos de OpenCV en 
c++.

## Lanzador grafico

Desde la raiz del repositorio se pueden compilar todos los proyectos a la vez
(los ejecutables quedan en `build/bin/Release/`):

```powershell
cmake -B build
cmake --build build --config Release
```

Despues se abre el lanzador (requiere Python 3.8+, Tkinter ya viene incluido):

```powershell
python launcher.py
```

El lanzador lista los proyectos, permite elegir las imagenes o carpetas que usa
cada uno, los ejecuta y muestra su salida de consola. El boton "Compilar todo"
hace los dos pasos de CMake anteriores.

### Informacion de cada proyecto

El panel "Informacion del proyecto" muestra el archivo `INFO.md` de la carpeta
de cada proyecto. Se escribe en Markdown sencillo (titulos `#`, listas, **negritas**,
`codigo`, enlaces e imagenes `![texto](capturas/foto.png)`).
Para ver los cambios hechos al archivo, vuelve a seleccionar el proyecto en la lista.

Las imagenes PNG y GIF se ven siempre; para JPG instala Pillow: `pip install pillow`.
