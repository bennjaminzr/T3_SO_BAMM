# T3_SO_BAMM: Simulador de asignación de archivos en disco

Tarea 3 de Sistemas Operativos (UDP). Simulador en consola, escrito en C++17, de la gestión del almacenamiento secundario con tres mecanismos de asignación de archivos: **contigua**, **enlazada** e **indexada**.

**Autores:** Matias Marchant y Benjamin Aguilera.

El disco se divide lógicamente en bloques y el programa simula la creación, eliminación y acceso a archivos en el tiempo, hasta que ya no cabe un archivo nuevo. Al terminar muestra estadísticas.

## Compilación y ejecución

Requiere Linux (o WSL) con `g++` y `make`:

```
sudo apt install build-essential
make
./simulador
```

`make` compila con `g++ -Wall -Wextra -std=c++17` y enlaza con `-lpthread`. No produce warnings. `make clean` borra los binarios.

El programa pide por consola, en este orden:

1. Tamaño del disco (MB).
2. Tamaño de bloque (KB).
3. Mecanismo de asignación: `contigua`, `enlazada` o `indexada`.
4. Tamaño mínimo de archivo (KB).
5. Tamaño máximo de archivo (KB).

Todos los valores se validan y se vuelven a pedir si son inválidos (no numéricos, cero, bloque mayor que el disco o que no lo divide exactamente, máximo menor que el mínimo, etc.).

Opciones de línea de comandos:

| Opción | Descripción |
|---|---|
| `--speed N` | Factor de aceleración del reloj simulado. `1` es tiempo real (por defecto); `50` hace que 30 s simulados duren 0,6 s reales. |
| `--seed N` | Semilla del generador aleatorio, para repetir una ejecución. `0` (por defecto) usa una semilla aleatoria. |

Ejemplo (entrada por pipe, 20 a 100 KB por archivo, reloj 50 veces más rápido):

```
printf '2\n4\ncontigua\n20\n100\n' | ./simulador --speed 50 --seed 7
```

## Qué hace la simulación

- **Creación:** cada 2 s se crea un archivo de tamaño aleatorio uniforme dentro del rango indicado. Los archivos no se crean físicamente: solo se registra qué bloques ocupan.
- **Desde t = 30 s, cada 5 s:**
  - se elimina un archivo aleatorio y se liberan sus bloques;
  - se simula un acceso a una posición aleatoria de un archivo aleatorio. Se muestra la posición, el bloque lógico, el bloque físico y la cantidad de accesos a disco necesarios para localizarlo.
- **Fragmentación externa:** se registra y se imprime después de cada creación y de cada eliminación.
- **Término:** la simulación termina cuando no se puede almacenar un archivo nuevo, ya sea por falta de espacio o, en contigua, porque ningún hueco contiguo alcanza. Entonces se imprimen las estadísticas finales.

Las líneas de salida tienen la forma:

```
[t=70s] CREA archivo 35 | 59 KB | 15 bloques [446 447 448 449 450 451 452 453 ...]
[t=75s] ELIMINA archivo 16 | 60 KB | libera 15 bloques [219 220 221 ...]
[t=75s] ACCESO archivo 36 | posición 28842 B | bloque lógico 7 | bloque físico 468 | 1 acceso a disco
```

## Mecanismos de asignación

| Mecanismo | Cómo asigna | Costo de acceso a un bloque lógico |
|---|---|---|
| Contigua | Un único tramo de bloques consecutivos, elegido con *first-fit* (el primer hueco libre suficientemente grande). | 1 acceso |
| Enlazada | Bloques libres cualesquiera. Cada bloque guarda un puntero de 4 B al siguiente, por lo que el espacio útil por bloque es `bloque − 4 B`. | `k + 1` accesos para el bloque lógico `k` (hay que recorrer la cadena) |
| Indexada | Bloques de datos cualesquiera, más bloques índice. En cada bloque índice caben `bloque / 4 − 1` punteros y el último apunta al siguiente bloque índice (índices encadenados). | Un acceso por cada bloque índice recorrido, más 1 por el bloque de datos (2 si el archivo cabe en un solo índice) |

## Decisiones de diseño

- **Tamaño de puntero de 4 B**, tanto en la enlazada como en los bloques índice.
- **Índices encadenados** en la indexada, en vez de multinivel: es más simple y permite archivos más grandes que un bloque índice.
- **First-fit** en la contigua.
- **Fragmentación externa** = `1 − (mayor hueco libre / bloques libres)`, y 0 si no hay bloques libres. Se calcula igual en los tres mecanismos, pero solo en la contigua impide asignar. También se muestran la cantidad de huecos y el mayor hueco.
- **Fragmentación interna** = espacio que sobra en el último bloque de datos de cada archivo.
- **Overhead:** en la enlazada son los punteros (4 B por bloque); en la indexada, los bloques índice completos.
- **Acceso lógico** por número de bloque lógico: la posición en bytes se convierte en `posición / espacio útil por bloque`.
- **Hilos:** hay tres hilos (creación, eliminación y acceso), sincronizados con un `std::mutex` que protege el disco, la tabla de archivos, el generador aleatorio y la salida por pantalla. Las esperas usan `std::condition_variable::wait_until` contra un instante absoluto (inicio + t / velocidad), de modo que no se acumula desfase.
- **Reloj simulado:** el tiempo simulado es el tiempo real multiplicado por `--speed`. Las estadísticas usan tiempo simulado, así que con la misma semilla el resultado es reproducible.

## Estadísticas finales

Al terminar se muestra: mecanismo, motivo de término, duración simulada, archivos creados, eliminados y presentes, utilización del disco, datos útiles, bytes de punteros o índices, fragmentación interna, fragmentación externa (final, promedio por evento y máxima), cantidad de accesos simulados y accesos a disco por localización (promedio y máximo). Si la simulación termina antes de t = 30 s, no hay accesos y se indica "sin accesos".

Ejemplo (contigua, disco de 2 MB, bloque de 4 KB, `--speed 50 --seed 7`):

```
===== Estadísticas finales =====
Mecanismo: contigua
Motivo de término: fragmentación externa (hay bloques libres pero ningún hueco contiguo alcanza)
Duración simulada: 92 s
Archivos: 45 creados | 13 eliminados | 32 presentes
Utilización del disco: 466 de 512 bloques (91.0%)
Datos útiles: 1860608 B (1817.0 KB)
Punteros/índices: 0 B (0.0 KB)
Fragmentación interna: 48128 B (47.0 KB)
Fragmentación externa: final 63.0% | promedio por evento 16.9% | máxima 67.2%
Accesos simulados: 13
Accesos a disco por localización: promedio 1.00 | máximo 1
```

## Estructura del código

| Archivo | Contenido |
|---|---|
| `main.cpp` | Lee los parámetros, crea el `Simulator` y lo ejecuta. |
| `params.hpp/cpp` | Lectura y validación de los parámetros y de las opciones `--speed` y `--seed`. |
| `disk.hpp/cpp` | Disco dividido en bloques: estado de cada bloque, búsqueda de huecos y cálculo de fragmentación externa. |
| `allocator.hpp` | Interfaz común de los mecanismos (`create`, `remove`, `access`) y estructuras `FileEntry` y `AccessResult`. |
| `contiguous.*`, `linked.*`, `indexed.*` | Los tres mecanismos de asignación. |
| `simulator.hpp/cpp` | Hilos de creación, eliminación y acceso, tabla de archivos y registro de fragmentación. |
| `stats.hpp/cpp` | Cálculo y formato de las estadísticas finales. |
| `Makefile` | Compilación. |

## Pruebas

El script `pruebas.sh` corre toda la batería:

```
bash pruebas.sh
```

Compila tres variantes (normal, `-fsanitize=thread` y `-fsanitize=address,undefined`) sin avisos y ejecuta los tres mecanismos con distintas configuraciones, semillas y velocidades, incluyendo discos pequeños que terminan antes de t = 30 s. En cada ejecución comprueba que las estadísticas sean coherentes con los eventos impresos (datos + overhead + fragmentación interna = bloques usados × tamaño de bloque, presentes = creados − eliminados, y que la fragmentación final, promedio y máxima coincidan con las muestras). También verifica que las entradas inválidas se rechacen.
