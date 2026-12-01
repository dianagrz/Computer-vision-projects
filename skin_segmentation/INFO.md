# Segmentación de piel

**Materia:** Agentes Inteligentes · **Técnica:** Umbrales en los espacios de color RGB y HSV

Detecta las regiones de piel en la imagen de la webcam y las resalta con un pseudocolor.

## Cómo funciona

Cada píxel se clasifica como piel si cumple **todas** estas reglas:

- **HSV:** tono `H` entre 0° y 50°, saturación `S` entre 0.23 y 0.68.
- **RGB:** `R > 95`, `G > 40`, `B > 20`, el rojo domina (`R > G` y `R > B`) y `|R − G| > 15`.

Los píxeles que cumplen las reglas se pintan de color cian sobre el cuadro original.

> Basado en [Human Skin Detection Using RGB, HSV and YCbCr Color Models](https://doi.org/10.48550/arXiv.1708.02694)

## Cómo usarlo

- Pon las manos o la cara frente a la cámara; las zonas detectadas se pintan.
- `ESC` cierra la ventana.

## Resultados

<table>
  <tr>
    <td align="center"><img src="results/image.png" alt="Piel detectada" width="450"><br>La cara, el cuello y la mano se marcan como piel; ojos, cejas, cabello y ropa quedan fuera</td>
  </tr>
</table>

_Por completar: en qué condiciones de luz funciona bien y en cuáles falla._
