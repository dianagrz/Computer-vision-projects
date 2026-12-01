# Seguimiento de texturas con LBP

**Técnica:** Local Binary Patterns (LBP) + distancia chi-cuadrada

Sigue en tiempo real una textura elegida por el usuario en la imagen de la webcam.


## Cómo funciona

1. La cámara se muestra en vivo hasta que el usuario **arrastra el ratón** sobre la textura a seguir; al soltar el botón se toma esa región del cuadro actual.
2. Se calcula el mapa **LBP** de la región (cada píxel se codifica comparándolo con sus 8 vecinos) y su histograma de 256 bins, que sirve como referencia.
3. En cada cuadro nuevo se recorren ventanas del mismo tamaño alrededor de la última posición conocida (radio de 40 px, paso de 5 px).
4. Para cada ventana se compara su histograma LBP con la referencia usando la **distancia chi-cuadrada**; se elige la más parecida.
5. Si la mejor distancia supera **0.5**, la textura se marca como perdida (recuadro rojo) y **se conserva la última posición para intentar recuperarla**.

En pantalla se muestran la distancia LBP y los cuadros por segundo.

> Basado en [Multiresolution gray-scale and rotation invariant texture classification with local binary patterns](https://ieeexplore.ieee.org/document/1017623). En este trabajo no se aplica la invarianza de la rotación.

## Cómo usarlo

- Con la cámara en vivo, arrastra el ratón sobre la textura; al soltar el botón comienza el seguimiento.
- `ESC` o la X de la ventana cierran el programa.

## Resultados

<table>
  <tr>
    <td align="center"><img src="results/image.png" alt="Textura seguida" width="450"><br>Seguimiento de un tablero de ajedrez: distancia LBP de 0.015 a 26 FPS</td>
  </tr>
</table>
