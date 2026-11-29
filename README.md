# Proyectos de Visión por Computadora

Este repositorio contiene algunas de las prácticas hechas para la materia 
de "Agentes Inteligentes". En particular, aplican conceptos de visión por
computadora implementados con apoyo de estructuras y métodos de OpenCV en 
c++.

## Como correr

´´´powershell
cmake -B .\build\ 
cmake --build .\build\
.\build\Debug\
´´´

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
