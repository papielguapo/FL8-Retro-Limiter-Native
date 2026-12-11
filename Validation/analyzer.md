# Visor nativo 0.4.3

La referencia se obtuvo ejecutando únicamente en una herramienta offline la DLL original de FL 8 (SHA-256 `b7f9f108dc8965ad66b675b4b2d73967c713e0399bc830785f8f7ee290d4e55b`). El plugin distribuido no la carga ni necesita un worker.

Se comprobaron las rutinas de acumulación `0048c16c`, dibujo `00489e9c`, conversión vertical `0048a488` y zoom `0048c90c` del binario de referencia:

- Área interior: 492 × 145 píxeles lógicos; historial circular de 984 columnas.
- Cada columna conserva picos de entrada y salida y extremos máximo/mínimo de ganancia y detector RMS. La entrada corresponde al audio retrasado, escalado por GAIN; la salida se toma antes del remuestreo y la cuantización añadidos.
- Escala vertical: `y = H − H × ln(1 + 2a) / (2 ln(3)) − 0.5`. Con H=145, amplitud 1 corresponde a y=72 y amplitud 4 a y=−0.5. No es una escala de dB uniforme.
- Zoom temporal: `max(16, round(sr × (0.0004125 × (601^(1−z/100)−1) + 0.0025)))` muestras por columna. El visor nativo utiliza la frecuencia del DAW.
- La captura depende de las muestras, no del tamaño del bloque del host. La pausa detiene la captura visual y conserva el historial sin parar el audio. El visor deja de avanzar tras la cola de silencio del núcleo.

`Tests/fixtures/analyzer-reference.bin` contiene seis valores por columna capturados del original con una señal sintética de 5,12 segundos: pulsos sinusoidales de 120 ms con decaimiento exponencial, repetidos cada 400 ms. La herramienta original midió 538 muestras por columna; la prueba separa esta frecuencia de captura (44,1 kHz) de la frecuencia de procesamiento (48 kHz). `integration.txt` muestra el error máximo de entrada, salida y extremos de ganancia al repetir esa señal en el núcleo nativo.

Las rutinas de rasterización `00474ce4`, `00474fb4`, `00489d2c` y sus tablas de cobertura/gamma se reconstruyeron en `OriginalRaster.h`. Se conserva el orden original de dibujo y lectura del anillo: la última columna visible toma el índice actual menos dos.

`Tests/fixtures/analyzer-cases` contiene 11 referencias: vista base, entrada, salida, envolvente y niveles por separado, SAT 500, puerta y compresor con knee normal, positivo y negativo, con y sin hover. `integration.txt` compara **784.740 píxeles** de estas escenas con cero diferencias.

`curve-matrix.bin` conserva 120 perfiles de umbral, ratio y knee, incluidas expansiones y extremos. `OriginalCurve.h` reproduce **21.240 coordenadas** de la curva de transferencia con igualdad binaria de float. Las operaciones respetan los redondeos intermedios del original.

Se verificaron clic izquierdo en el gráfico para pausar y clic central para restablecer zoom. El triángulo superior desactiva la entrada visual, reproduciendo el comportamiento observado de FL 8. Los seis controles laterales usan fotogramas de sus estados originales.

Las lecturas con unidades, doble clic izquierdo para editar y doble clic derecho/botón central a cero, menú de edición y barra plegable son ampliaciones solicitadas de la interfaz. La escala y la visibilidad de la barra persisten. Las pruebas cubren también edición sin sufijo de unidad, coma decimal, porcentajes y copia/pegado numérico de los 18 controles sin modificar el portapapeles del usuario durante las pruebas.

La igualdad visual se establece en el tamaño lógico original para estas referencias concretas. No se afirma una enumeración exhaustiva de todas las entradas IEEE-754, estados, escalas del escritorio o comportamientos del wrapper de cada DAW.

En 0.4.3, la curva aparece con hover sobre el visor o mientras se arrastra, se usa la rueda o se edita THRES/KNEE/RATIO. En reposo queda oculta. La línea horizontal THRES conserva su visibilidad. El caso `comp-nohover` vuelve a compararse con su propia referencia original.

La edición es un TextEditor hijo de NativeSkin, limitado al mismo recuadro bajo el control. Las pruebas ejercitan las teclas Enter y Escape, el rechazo de entradas no válidas, la posición y altura de la caja, el balance de gestos y la aparición/desaparición de la curva. No se crea AlertWindow ni otra ventana modal para editar.
