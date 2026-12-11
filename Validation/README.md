# Comprobaciones de la versión 0.2.1

La corrección 0.2.1 afecta a los gráficos de COMP. `integration.txt` incluye una comprobación nueva: el fotograma central del atlas del ratio debe coincidir píxel por píxel con la imagen original de COMP. La comparación de 84 perfiles de audio y los controles de la interfaz corresponden a 0.2.0, cuyo código de procesamiento y gestos no ha cambiado.

- `dsp-regression.json`: 84 casos, 84 aprobados y cero muestras diferentes. Son 28 perfiles de parámetros a 44,1, 48 y 96 kHz, con 32.768 frames estéreo por caso.
- `integration.txt`: procesamiento mediante el AudioProcessor, guardado de parámetros, profundidad de bits, reescalado y todos los modos de remuestreo.
- `skin-and-controls.txt`: carga de recursos, igualdad de píxeles de la interfaz en reposo, gestos, curvas discretas, selectores con rueda y reescalado.
- `pluginval.json`: pluginval nivel 5, 17 pruebas aprobadas, incluidas automatización, estado, audio, buses y el validador VST3. Se omitieron las pruebas de ventanas de pluginval; la interfaz se comprobó por separado sin controlar el escritorio.

La referencia de audio es la DLL original de FL 8 ejecutada únicamente por una herramienta offline. Los buffers temporales de referencia y del núcleo nativo están alineados a 16 bytes: algunas rutinas SSE originales redondean de forma diferente según la partición de alineación.

La igualdad de audio se comprueba con resampling Off y 32-bit float. El remuestreo y la cuantización son etapas adicionales que alteran la señal deliberadamente. Los fixtures básicos, todos sintéticos, se incluyen en `Tests/fixtures`.

El alcance es el de estas señales, parámetros y frecuencias comprobados. No representa una enumeración de todos los patrones IEEE-754 posibles; los extremos de exponenciales y los valores no normales no tienen una comparación exhaustiva. Las trazas del analizador son nativas y los iconos laterales/de zoom todavía son visuales.
