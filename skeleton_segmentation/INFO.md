# Segmentación y esqueleto

**Materia:** Agentes Inteligentes · **Técnica:** Segmentación por color en Lab, morfología y transformada de distancia

Separa el objeto principal del fondo de una imagen y obtiene su esqueleto.

## Cómo funciona

1. **Segmentación:** la imagen se suaviza y se pasa al espacio **Lab**. Se calcula el color promedio (dominado por el fondo) y la distancia de cada píxel a ese promedio en los canales `a` y `b`. Un umbral de **Otsu** sobre esa distancia separa objeto y fondo.
2. **Limpieza morfológica:** se aplica una **apertura** (2 iteraciones) para quitar puntos aislados y un **cierre** (4 iteraciones) para rellenar huecos. Erosión y dilatación están implementadas a mano con un elemento estructurante de 3×3.
3. **Esqueleto:** se calcula la **transformada de distancia** (distancia de cada píxel al fondo) con dos pasadas, una hacia adelante y otra hacia atrás. Se conservan los píxeles cuya distancia es mayor o igual que la de sus 4 vecinos: son los máximos locales, que forman el eje del objeto.

## Cómo usarlo

- Elige una imagen con un objeto que contraste con el fondo.
- Se abren tres ventanas: original, segmentación y esqueleto. Cualquier tecla las cierra.

## Resultados

<table>
  <tr>
    <td align="center"><img src="gato.jpeg" alt="Gato" width="230"><br>Original</td>
    <td align="center"><img src="results/gato_segmentation.png" alt="Segmentación" width="230"><br>Segmentación</td>
    <td align="center"><img src="results/gato_skeleton.png" alt="Esqueleto" width="230"><br>Esqueleto</td>
  </tr>
</table>

<table>
  <tr>
    <td align="center"><img src="termo.jpeg" alt="Termo" width="230"><br>Original</td>
    <td align="center"><img src="results/termo_segmentation.png" alt="Segmentación" width="230"><br>Segmentación</td>
    <td align="center"><img src="results/termo_skeleton.png" alt="Esqueleto" width="230"><br>Esqueleto</td>
  </tr>
</table>
