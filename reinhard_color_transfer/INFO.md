# Transferencia de color de Reinhard

**Materia:** Agentes Inteligentes · **Técnica:** Ajuste de media y desviación estándar por canal

Hace que una imagen adopte la paleta de colores de otra imagen de referencia.

![Imagen de referencia](referencia.png)

## Cómo funciona

1. Se calcula la **media** y la **desviación estándar** de cada canal en la imagen original (`s`) y en la de referencia (`r`).
2. Cada píxel se transforma, canal por canal, con:

```
nuevo = (pixel − media_s) · (desv_r / desv_s) + media_r
```

3. Así la imagen resultante tiene la misma distribución de color (media y contraste) que la referencia.

> Nota: el método original de Reinhard trabaja en el espacio de color lαβ; esta versión aplica la fórmula directamente en BGR.

## Cómo usarlo

- Elige la imagen a modificar y la imagen de referencia.
- Cualquier tecla cierra la ventana del resultado.

## Resultados
