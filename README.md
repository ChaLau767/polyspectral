# Polyspectral

**Analizador de espectro multipista,** para VST3, CLAP, AU y como aplicación independiente, en macOS y Windows, en el espíritu de MMultiAnalyzer.

Ponés una instancia en cada pista que te interesa y las instancias se encuentran solas: cualquiera de sus ventanas muestra los espectros de todas las pistas juntos, marca dónde **chocan** entre sí y compara su **loudness**. Su herramienta central es la **deharmonización**: baja los armónicos de cada sonido armónico y deja a la vista sus fundamentales, con el nombre de cada nota.

Sirve para mezclar (dónde se pisan el bombo y el bajo), para componer (qué alturas y qué regiones del espectro ocupa cada capa) y para enseñar (ver un acorde, una serie armónica o un formante mientras suena).

![Interfaz de Polyspectral](docs/captura.png)

## Descargar e instalar

1. Entrá a **[Releases](../../releases)** y bajá el paquete de tu sistema: `Polyspectral-…-macOS.zip` o `Polyspectral-…-Windows.zip`.
2. Descomprimilo y seguí las instrucciones del archivo `LEEME.txt` que viene adentro. Hay un instalador para cada sistema.

Las versiones de prueba, que todavía no se publicaron como Release, están en la pestaña **[Actions](../../actions)**: abrí la última compilación exitosa y bajá el paquete desde *Artifacts* (hace falta una cuenta de GitHub).

## Cómo se usa

- **Insertá Polyspectral en cada pista** que quieras ver (en Reaper, como efecto, en cualquier lugar de la cadena). No cambia el audio: lo deja pasar tal cual y analiza una copia.
- **Abrí cualquiera de las instancias**: la ventana muestra todas las pistas. La pista de esa ventana dice *aquí* en la lista y empieza en **foco**: su curva va rellena y más brillante, y las colisiones se miden contra ella.
- **Lista de pistas** (a la derecha): clic en el nombre para poner una pista en foco; clic en el punto de color para mostrarla u ocultarla. Cada pista tiene su loudness **momentáneo** (barra y número, LUFS M) y de **corto plazo** (la raya blanca). En modo *Esta pista*, una barra roja debajo de cada pista dice cuánto choca con la pista en foco: la más larga es la que más le compite.
- **En Reaper** (VST3), cada pista aparece con su nombre y su color, en el orden del proyecto. En otros programas aparece el nombre que el programa le pase al plugin, o *Pista 1, Pista 2…*
- **Pasando el mouse por el gráfico** se ve la frecuencia, la nota más cercana con su desvío en cents y el nivel de cada pista en ese punto, ordenadas de la más fuerte a la más débil, y con qué pista choca.
- **Eje** (arriba): frecuencias en Hz o en notas (Do4 es el do central, como en Reaper).
- **Idioma**: botones EN / ES. Los parámetros aparecen en inglés en el DAW.

Cada ventana tiene sus propios ajustes: dos pistas pueden mirar lo mismo de maneras distintas. Todos los ajustes son parámetros del DAW, con su propia automatización.

## Deharmonización

Polyspectral busca los picos del espectro de cada pista, los agrupa en series armónicas (cada pico que no se explica como armónico de uno más grave se prueba como fundamental) y baja cada armónico hasta el nivel que lo rodea. Lo que queda son las fundamentales: las alturas que se oyen.

| Control | Qué hace |
|---|---|
| Cantidad | 0 %: el espectro como es. 100 %: cada armónico baja hasta el nivel que lo rodea. En el medio, una parte (en dB). |
| Tolerancia | Cuánto puede alejarse un pico de un múltiplo exacto y seguir siendo armónico, en cents. Subila para sonidos poco armónicos: piano, campanas, cuerdas con mucha tensión. |
| Armónicos | Cuántos armónicos de cada fundamental se bajan (hasta 64). |
| Notas | Nombra las fundamentales de la pista en foco, en el gráfico (por ejemplo *La1 +2¢*). Funciona también con la cantidad en 0 %. |

Para que un grupo de picos cuente como serie hacen falta al menos dos armónicos (uno de ellos entre el 2.º y el 4.º), o un 2.º o 3.º muy bien afinado. Los picos tienen que sobresalir del ruido que los rodea, así que el ruido casi no cambia.

Como cualquier deharmonizador, toma la nota más grave como la que explica a las demás: en un acorde con una octava (Do3 y Do4), el Do4 se lee como armónico del Do3. Las notas que no tienen relación armónica entre sí (un acorde de Do mayor, por ejemplo) quedan separadas.

## Colisiones

Dos pistas chocan en una frecuencia cuando las dos superan el **Umbral** y están a menos de **Cercanía** dB entre sí. Cuanto más parejas y más fuertes, más intenso el rojo: en columnas suaves sobre el gráfico y en la franja de abajo.

- **Esta pista**: solo los choques de la pista en foco con las demás.
- **Cualquier par**: cualquier par de pistas visibles.
- Las pistas ocultas no cuentan.

## Vista

| Control | Qué hace |
|---|---|
| Respuesta | Qué tan rápido siguen las curvas al sonido: corto para ver el detalle, largo para el balance general. |
| Pendiente | Sube los agudos y baja los graves alrededor de 1 kHz. Con 3 dB/oct el ruido rosa se ve plano, más cerca de cómo oímos una mezcla. |
| Piso y Techo | El rango de niveles del gráfico. |
| Suavizado | Promedia el espectro en una fracción de octava. Sin suavizado, cada pico conserva su altura. |
| Normalizar | Cada curva con su punto más fuerte arriba: compara formas, no niveles. |
| Máximos | Guarda el nivel más alto de cada frecuencia (línea punteada). Un clic en el gráfico lo borra. |
| Infinito | Promedia todo desde que se enciende: el espectro de conjunto de un pasaje. |
| Congelar | Detiene las curvas. |

El análisis usa una FFT de 8192 puntos (unos 6 Hz de resolución a 48 kHz) con ventana de Hann y 75 % de superposición. El loudness sigue la norma ITU-R BS.1770 / EBU R128.

## Sincronía

Reaper procesa las pistas por adelantado, y no todas en el mismo momento. Para que las curvas comparen el mismo instante, mientras el transporte avanza cada ventana espera a que todas las pistas hayan llegado al mismo punto de la línea de tiempo.

## Límites

- Las instancias se ven entre sí solo si son del **mismo formato** (todas VST3, o todas CLAP) y corren en el **mismo proceso**. En Reaper, si un plugin está configurado para correr en un proceso aparte (*Run as: separate process / dedicated process*), esa instancia no ve a las demás.
- Se analizan los dos primeros canales de cada pista (en pistas mono, el único). Las pistas multicanal se aceptan, hasta 64 canales, y el audio pasa completo.
- La aplicación independiente analiza la entrada de audio de la computadora: sirve para mostrar un micrófono en clase (en *Options* desmarcá *Mute audio input*, que viene marcado para evitar acoples), pero sola no tiene otras pistas que comparar.

## Compilar

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Con `-DPOLY_SNAPSHOT=ON` se compilan también las pruebas: `polyspectral_snapshot --check` hace sonar cinco pistas sintéticas juntas (bombo, bajo, acorde de piano, voz y platillos) y comprueba lo que ve la ventana; `polyspectral_snapshot --png captura.png --deharm 70` guarda la imagen de arriba.

## Licencia

GNU AGPL 3.0. Podés usarlo, compartirlo y modificarlo libremente. Las tipografías Archivo e IBM Plex Mono se distribuyen con la licencia SIL Open Font License.

Lautaro Martín Vieyra, 2026.
