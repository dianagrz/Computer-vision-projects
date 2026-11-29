# Características de Fourier para texturas

**Técnica:** Espectro de potencia de Fourier

Extrae un vector de características de Fourier para cada ventana de las texturas de Brodatz y lo guarda en un CSV para entrenar un clasificador (ver `classifier.ipynb`).

## Cómo funciona

1. Cada imagen se divide en ventanas de **64×64** píxeles.
2. A cada ventana se le calcula la transformada de Fourier y su distribución normalizada `p(u,v) = |F|² / Σ|F|²`.
3. De esa distribución se obtiene un vector de 8 características:
   - **E1–E4:** energía en 4 bandas radiales de frecuencia.
   - **H:** entropía espectral.
   - **C:** concentración espectral.
   - **rho_mean** y **sigma_rho:** media y desviación de la frecuencia radial.
4. Cada ventana se escribe como una fila del CSV: `label,row,E1,...,sigma_rho`.

## Cómo usarlo

- Elige la carpeta con las imágenes de Brodatz y el archivo CSV de salida.
- El avance aparece en el panel de salida.

## Resultados

_Por completar: precisión del clasificador entrenado con estas características._

## Conclusiones

_Por completar._
