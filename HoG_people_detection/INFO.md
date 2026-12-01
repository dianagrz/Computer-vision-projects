# Detección de personas con HoG

**Técnica:** Histogramas de Gradientes Orientados (HoG) + SVM

Detecta personas en tiempo real con la webcam y sigue a la que está más cerca de la cámara.

## Cómo funciona

1. Se carga el descriptor HoG de OpenCV con el **SVM pre-entrenado para personas** (`getDefaultPeopleDetector`).
2. Cada cuadro se reduce a la mitad con `pyrDown` para acelerar la búsqueda.
3. Mientras no se sigue a nadie, se busca en todo el cuadro con `detectMultiScale`. Se elige la **última detección**, que por el orden de búsqueda de HoG corresponde a la persona más cercana.
4. Una vez encontrada, solo se busca en una **ventana alrededor de su última posición** (64 px de margen), lo que es mucho más rápido que revisar todo el cuadro.
5. Si la persona se pierde, se vuelve a buscar en todo el cuadro.

## Cómo usarlo

- Párate frente a la cámara con el cuerpo visible; el recuadro verde indica a quién se sigue.
- `ESC` o la X de la ventana cierran el programa.

## Resultados

<table>
  <tr>
    <td align="center"><img src="results/found.png" alt="Persona encontrada" width="330"><br>Persona detectada y en seguimiento</td>
    <td align="center"><img src="results/not_found.png" alt="Persona no encontrada" width="330"><br>Sin personas en la escena</td>
  </tr>
</table>

- Nota: Por el método elegido para buscar a las personas, solo detecta a una persona a la vez.