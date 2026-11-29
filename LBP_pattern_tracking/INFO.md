# Seguimiento de texturas con LBP

**Técnica:** Local Binary Patterns (LBP) + distancia chi-cuadrada

Sigue en tiempo real una textura elegida por el usuario en la imagen de la webcam.


## Cómo funciona

1. Se captura un cuadro y el usuario **selecciona la región** con la textura a seguir.
2. Se calcula el mapa **LBP** de la región (cada píxel se codifica comparándolo con sus 8 vecinos) y su histograma de 256 bins, que sirve como referencia.
3. En cada cuadro nuevo se recorren ventanas del mismo tamaño alrededor de la última posición conocida (radio de 40 px, paso de 5 px).
4. Para cada ventana se compara su histograma LBP con la referencia usando la **distancia chi-cuadrada**; se elige la más parecida.
5. Si la mejor distancia supera **0.5**, la textura se marca como perdida (recuadro rojo) y se conserva la última posición para intentar recuperarla.

En pantalla se muestran la distancia LBP y los cuadros por segundo.

## Cómo usarlo

- Arrastra un rectángulo sobre la textura y presiona `ENTER` (o `ESPACIO`) para confirmar.
- `ESC` cierra la ventana.

## Resultados
