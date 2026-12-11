# Visor nativo 0.3.0

La referencia se obtuvo ejecutando únicamente en una herramienta offline la DLL original de FL 8 (SHA-256 `b7f9f108dc8965ad66b675b4b2d73967c713e0399bc830785f8f7ee290d4e55b`). El plugin distribuido no la carga ni necesita un worker.

Se comprobaron las rutinas de acumulación `0048c16c`, dibujo `00489e9c`, conversión vertical `0048a488` y zoom `0048c90c` del binario de referencia:

- Área interior: 492 × 145 píxeles lógicos; historial circular de 984 columnas.
- Cada columna conserva picos de entrada y salida y extremos máximo/mínimo de ganancia y detector RMS. La entrada corresponde al audio retrasado, escalado por GAIN; la salida se toma antes del remuestreo y la cuantización añadidos.
- Escala vertical: `y = H − H × ln(1 + 2a) / (2 ln(3)) − 0.5`. Con H=145, amplitud 1 corresponde a y=72 y amplitud 4 a y=−0.5. No es una escala de dB uniforme.
- Zoom temporal: `max(16, round(sr × (0.0004125 × (601^(1−z/100)−1) + 0.0025)))` muestras por columna. El visor nativo utiliza la frecuencia del DAW.
- La captura depende de las muestras, no del tamaño del bloque del host. La pausa detiene la captura visual y conserva el historial sin parar el audio. El visor deja de avanzar tras la cola de silencio del núcleo.

`Tests/fixtures/analyzer-reference.bin` contiene seis valores por columna capturados del original con una señal sintética de 5,12 segundos: pulsos sinusoidales de 120 ms con decaimiento exponencial, repetidos cada 400 ms. La herramienta original midió 538 muestras por columna; la prueba separa esta frecuencia de captura (44,1 kHz) de la frecuencia de procesamiento (48 kHz). `integration.txt` muestra el error máximo de entrada, salida y extremos de ganancia al repetir esa señal en el núcleo nativo.

Los cuatro selectores, pausa, rueda del visor y arrastre del zoom tienen comprobaciones automatizadas sin controlar el escritorio. El render utiliza los colores aditivos y el fondo de referencia, con un rasterizador nativo nuevo. Las diferencias de antialiasing no se consideran equivalencia píxel a píxel. La curva de transferencia interactiva del compresor y todos los menús contextuales del editor original no están reproducidos en esta versión.
