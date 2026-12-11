# FL8 Retro Limiter Native

VST3 estéreo para Windows x64 que reconstruye el comportamiento de Fruity Limiter de FL Studio 8 y añade **Fruity Loops Resampling** después del limitador.

El audio y la interfaz funcionan dentro del proceso del DAW: **sin FL8Worker, sin abrir FL Studio y sin cargar sus DLL originales**.

La versión **0.4.2** mantiene la curva de transferencia y la línea THRES visibles al seleccionar COMP, incluso sin pasar el ratón. También cambia los gestos: doble clic izquierdo para editar; doble clic derecho o botón central para resetear a cero físico.

La versión **0.4.1** coloca una lectura compacta bajo el control seleccionado, sin el nombre del parámetro.

La versión **0.4.0** reproduce el visor original píxel por píxel en 11 escenas verificadas, incluida la curva de COMP. Añade lectura de valores, edición y copia/pegado en unidades físicas, doble clic izquierdo a cero y barra inferior plegable.

![Fotogramas corregidos del ratio](docs/images/ratio-frames.png)

![Vista del limitador](docs/images/limiter.png)

## Funciones

- Ajuste inicial de **Basic with limiter**, con ganancia nativa 1288, aproximadamente **+5,46 dB**.
- Limitador, compresor, saturación suave y puerta de ruido.
- Remuestreo de Console Link, mostrado como **Fruity Loops Resampling**: Off, Linear, Hermite y modos sinc de hasta 512 puntos. Inicio en **6-point Hermite**.
- Salida seleccionable de **16 bits, 24 bits o 32-bit float**. Inicio en 32-bit float.
- Frecuencia de muestreo proporcionada por el DAW y compensación de latencia.
- Interfaz con vistas de limitador y compresor; tamaño recordado entre aperturas.

![Visor con audio](docs/images/analyzer.png)

En COMP, la curva de transferencia y el umbral permanecen visibles; responden a THRES, KNEE y RATIO sin necesidad de hover.

![Curva visible en COMP](docs/images/comp-curve.png)

![Vista del compresor](docs/images/compressor.png)

## Controles

| Acción | Resultado |
|---|---|
| Arrastrar un knob | Cambiar el valor |
| Rueda sobre un knob | Cambiar el valor |
| Shift + arrastre o rueda | Ajuste fino de controles continuos |
| Rueda sobre una curva | Avanzar una de sus ocho posiciones |
| Clic en una curva | Abrir el menú de posiciones 1–8 |
| Rueda sobre calidad o bits | Cambiar la opción del selector |
| Doble clic izquierdo | Editar el valor; la unidad es opcional |
| Clic derecho sobre knob o recuadro de valor | Reset, Copy value, Paste value, Edit value… y ajuste de la plantilla |
| Doble clic derecho o pulsar la rueda sobre un control | Cero físico: 0 dB, 0 ms, 0 %; ratio 1:1 y curvas en su mínimo 1 |
| Clic izquierdo sobre el gráfico | Pausar o reanudar el historial visual; el audio continúa |
| Clic central sobre el gráfico | Restablecer el zoom a 50 |
| Flecha inferior junto a los knobs | Ocultar o mostrar la barra de resampling/bits, conservando el reescalado |
| Cuatro iconos laterales | Mostrar u ocultar entrada, salida, envolventes y líneas de nivel |
| Arrastrar el deslizador lateral del visor | Cambiar el zoom temporal |
| Rueda sobre el visor | Cambiar el zoom temporal en pasos de 5 |
| Pasar el ratón por el visor | Consultar nivel del punto |
| Esquina inferior derecha | Reescalar la ventana |

El recuadro pequeño bajo el control seleccionado muestra solo el valor y su unidad. La lectura no incluye el nombre del control y sigue disponible con la barra oculta.

En **Edit value…** y al pegar no hace falta escribir la unidad: `-3` en GAIN significa −3 dB; `120` en REL significa 120 ms; `4.3` en RATIO significa 4.3:1; `25` en KNEE significa 25 %. También se aceptan unidades explícitas y coma decimal. Los valores se ajustan a la resolución nativa del control. Copy value conserva precisión adicional para que el pegado no pierda el ajuste.

![Lectura del valor](docs/images/dialing.png)

![Barra inferior oculta](docs/images/compact.png)

![Interfaz reescalada al 150 %](docs/images/compressor-150.png)

## Instalación

Descarga el ZIP de [Releases](https://github.com/papielguapo/FL8-Retro-Limiter-Native/releases), extráelo y copia la carpeta completa `FL8 Retro Limiter Native.vst3` a:

```text
C:\Program Files\Common Files\VST3
```

Actualiza la lista de plugins de tu DAW y busca **FL8 Retro Limiter Native**. Tiene una identidad VST3 distinta de la versión anterior con worker, por lo que pueden coexistir.

El ZIP también incluye `Install.ps1`, que se ejecuta desde PowerShell como administrador. Comprueba el hash del binario y copia únicamente este producto a la carpeta VST3.

## Audio y remuestreo

La cadena es: **limitador → remuestreo retro → cuantización de salida**.

El remuestreo utiliza el recorrido interno 8:7:8 de Console Link para aportar color; mantiene la frecuencia de entrada y salida elegida por el DAW. Seleccionar Off permite escuchar únicamente el limitador.

Los modos de 16 y 24 bits cuantizan y limitan la señal al rango entero correspondiente, sin dither adicional. El bus del DAW sigue transportando muestras de coma flotante. En 32-bit float no se aplica esa cuantización.

## Validación

Se comparó el núcleo nativo con la DLL original ejecutada únicamente como referencia de pruebas: **84 casos de audio**, correspondientes a 28 ajustes a 44,1, 48 y 96 kHz. Incluyen impulsos, tonos, sobrecarga, ruido y silencio, con variaciones de ganancia, techo, tiempos, curvas, saturación, puerta y compresor.

En esos casos, con el remuestreo desactivado y salida de 32-bit float, la comparación es **idéntica muestra por muestra**. La referencia usa buffers temporales alineados a 16 bytes, igual que el núcleo nativo; la alineación afecta al orden de cálculo de algunas rutinas SSE originales. Los resultados y el alcance están en [Validation](Validation).

La interfaz en reposo conserva los recursos visuales de referencia. Los knobs usan 257 fotogramas visuales, manteniendo la resolución completa del parámetro. El visor acumula picos por muestras, toma la ganancia real del núcleo antes del remuestreo y conserva máximos y mínimos de las envolventes. Sus selectores, pausa y zoom temporal tienen acciones nativas; zoom y visibilidad se guardan con el proyecto. Véase [la comparación del visor](Validation/analyzer.md). Se reconstruyeron sus rutinas de cobertura, mezcla y suavizado: 11 escenas del visor, 784.740 píxeles, sin diferencias; 120 perfiles de la curva de COMP, 21.240 coordenadas, sin diferencias. Esto describe los casos comprobados, no una prueba exhaustiva de todos los estados posibles.

## Compilación

Requiere Windows x64, Visual Studio con C++ y MASM, CMake 3.22 o posterior y un checkout local de JUCE 8.

```powershell
cmake -S . -B build -A x64 -DJUCE_PATH="C:/ruta/a/JUCE"
cmake --build build --config Release --target FL8Retro_VST3 FL8Checks
```

El VST3 se genera en `build/FL8Retro_artefacts/Release/VST3/`. Las imágenes se incrustan durante la compilación. No se necesitan ejecutables auxiliares ni DLL de Image-Line en tiempo de ejecución.

## Créditos

Proyecto independiente de **papielguapo**, sin afiliación con Image-Line. FL Studio y Fruity Limiter son referencias a productos y marcas de sus respectivos titulares. La apariencia toma como referencia la interfaz original de FL 8. JUCE y los recursos de terceros conservan sus propios términos; consulta [NOTICE.md](NOTICE.md).
