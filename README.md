# FL8 Retro Limiter Native

VST3 estéreo para Windows x64 que reconstruye el comportamiento de Fruity Limiter de FL Studio 8 y añade **Fruity Loops Resampling** después del limitador.

El audio y la interfaz funcionan dentro del proceso del DAW: **sin FL8Worker, sin abrir FL Studio y sin cargar sus DLL originales**.

La versión **0.3.0** añade el visor con áreas de picos, envolvente real de ganancia, escala no lineal y zoom temporal del original. Funcionan los cuatro selectores laterales y la pausa.

La versión **0.2.1** corrige el fondo de los fotogramas del ratio y de los demás knobs de COMP: al moverlos ya no aparecen recortes de la pestaña LIMIT.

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
| Doble clic derecho | Restablecer el valor inicial de la plantilla |
| Triángulo superior izquierdo del visor | Pausar o reanudar el historial visual; el audio continúa |
| Cuatro iconos laterales | Mostrar u ocultar entrada, salida, envolventes y líneas de nivel |
| Arrastrar el deslizador lateral del visor | Cambiar el zoom temporal |
| Rueda sobre el visor | Cambiar el zoom temporal en pasos de 5 |
| Pasar el ratón por el visor | Consultar nivel y tiempo del punto |
| Esquina inferior derecha | Reescalar la ventana |

El doble clic izquierdo no abre una caja de edición numérica.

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

La interfaz en reposo conserva los recursos visuales de referencia. Los knobs usan 257 fotogramas visuales, manteniendo la resolución completa del parámetro. El visor acumula picos por muestras, toma la ganancia real del núcleo antes del remuestreo y conserva máximos y mínimos de las envolventes. Sus selectores, pausa y zoom temporal tienen acciones nativas; zoom y visibilidad se guardan con el proyecto. Véase [la comparación del visor](Validation/analyzer.md). El dibujo usa un rasterizador nuevo: no se afirma igualdad exhaustiva de cada píxel ni de todas las interacciones del editor original.

## Compilación

Requiere Windows x64, Visual Studio con C++ y MASM, CMake 3.22 o posterior y un checkout local de JUCE 8.

```powershell
cmake -S . -B build -A x64 -DJUCE_PATH="C:/ruta/a/JUCE"
cmake --build build --config Release --target FL8Retro_VST3 FL8Checks
```

El VST3 se genera en `build/FL8Retro_artefacts/Release/VST3/`. Las imágenes se incrustan durante la compilación. No se necesitan ejecutables auxiliares ni DLL de Image-Line en tiempo de ejecución.

## Créditos

Proyecto independiente de **papielguapo**, sin afiliación con Image-Line. FL Studio y Fruity Limiter son referencias a productos y marcas de sus respectivos titulares. La apariencia toma como referencia la interfaz original de FL 8. JUCE y los recursos de terceros conservan sus propios términos; consulta [NOTICE.md](NOTICE.md).
