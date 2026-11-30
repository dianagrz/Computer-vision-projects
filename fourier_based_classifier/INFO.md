# Características de Fourier para texturas

**Técnica:** Espectro de potencia de Fourier + clasificador KNN

Extrae un vector de características de Fourier para cada ventana de las texturas de Brodatz y lo guarda en un CSV. Después, en `classifier.ipynb`, se entrena un clasificador que identifica de qué textura viene cada ventana.

## Cómo funciona

### Extracción de características (C++)

1. Cada imagen se divide en ventanas de **64×64** píxeles.
2. A cada ventana se le calcula la transformada de Fourier y su distribución normalizada `p(u,v) = |F|² / Σ|F|²`.
3. De esa distribución se obtiene un vector de 8 características:
   - **E1–E4:** energía en 4 bandas radiales de frecuencia.
   - **H:** entropía espectral.
   - **C:** concentración espectral.
   - **rho_mean** y **sigma_rho:** media y desviación de la frecuencia radial.
4. Cada ventana se escribe como una fila del CSV: `label,row,E1,...,sigma_rho`.

### Clasificación (Python, `classifier.ipynb`)

1. Se usan las **111 texturas** de Brodatz, con 100 ventanas por imagen (11 100 en total), organizadas en 10 filas de la cuadrícula de cada imagen.
2. **División por filas:** las filas 0–6 se usan para entrenar y validar (7 770 ventanas) y las filas 7–9 se reservan como prueba (3 330 ventanas, 30 por textura). Al separar por filas completas, las ventanas de prueba no son vecinas de las de entrenamiento, así que no se comparten pedazos casi iguales de la misma zona.
3. **Validación cruzada agrupada** (`GroupKFold` con 7 grupos, uno por fila): igual que en la prueba, nunca se valida con ventanas de una fila que se usó para entrenar.
4. El modelo es un pipeline de `StandardScaler` + `KNeighborsClassifier`, evaluado con *accuracy* y **F1 macro** (multiclase).

## Cómo usarlo

- Elige la carpeta con las imágenes de Brodatz y el archivo CSV de salida.
- El avance aparece en el panel de salida.
- Abre `classifier.ipynb` para entrenar y evaluar el clasificador con el CSV generado.

## Resultados

### Selección de características

Aunque el dataset tiene pocas características, se probó con `SelectKBest` (prueba F de ANOVA) si alguna generaba ruido, quedándose con las *k* mejores:

| k | Características | F1 macro (CV) |
|---|---|---|
| 1 | E2 | 0.056 |
| 3 | E1, E2, E3 | 0.264 |
| 5 | E1–E4, rho_mean | 0.358 |
| 7 | E1–E4, H, rho_mean, sigma_rho | 0.459 |
| **8** | **todas** | **0.465 ± 0.025** |

Cada característica que se agrega mejora el resultado, así que **ninguna resulta ser ruido** y se conservan las 8. Por su puntaje F, las más relevantes son las energías radiales (E2, E1, E3), luego la frecuencia radial media, E4, la entropía, la dispersión radial y, por último, la concentración espectral.

### Número de vecinos

Se probó KNN con *k* de 2 a 19 vecinos. El mejor F1 macro en validación fue con **k = 6** (0.468), aunque entre 4 y 11 vecinos la diferencia es menor a 0.01.

### Desempeño en prueba

Con las filas 7–9, que no se usaron en ningún paso anterior:

| Métrica | Valor |
|---|---|
| Accuracy | **0.448** |
| F1 macro | **0.435** |

El azar con 111 clases daría menos de 0.01, pero el desempeño varía mucho entre texturas:

- **6 texturas se clasifican perfectamente** (D6, D16, D17, D21, D53, D93) y 12 alcanzan al menos un 90 % de acierto.
- **6 texturas no se aciertan nunca** (D9, D45, D54, D86, D97, D99) y 30 quedan por debajo del 20 %.
- La mediana de acierto por textura es 40 %.

<table>
  <tr>
    <td align="center"><img src="figuras/matriz_confusion.png" alt="Matriz de confusión" width="330"><br>Matriz de confusión normalizada (KNN, k = 6)</td>
    <td align="center"><img src="figuras/acierto_por_imagen.png" alt="Acierto por imagen" width="330"><br>Porcentaje de acierto por textura, de menor a mayor</td>
  </tr>
</table>

## Conclusiones

Aunque el desempeño varía bastante entre imágenes, las que mejor se clasifican son las que tienen **patrones constantes y pequeños**. Por el contrario, las texturas con patrones más irregulares tienen porcentajes de acierto muy bajos: una ventana de 64×64 no alcanza a capturar un patrón que cambia a lo largo de la imagen.

Aunque el accuracy global es bajo, este modelo podría funcionar muy bien con un conjunto de texturas más homogéneas, como muestran los aciertos altos en los mejores casos.
