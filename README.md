# Simulador de asignación de archivos

Tarea 3 de Sistemas Operativos.

## Descripción

El objetivo del programa es simular en C tres mecanismos de asignación de archivos en disco: contigua, enlazada e indexada.

El programa lee y valida la configuración ingresada por el usuario. Luego calcula la cantidad de bloques completos que caben en el disco usando la equivalencia de 1 MB a 1024 KB.

Los bloques se numeran desde cero. Para cada bloque el disco registra si está libre, si guarda datos o si es un bloque índice, y a qué archivo pertenece. Así se puede saber en todo momento qué bloques ocupa cada archivo y dónde están.

En la asignación contigua, el programa busca el primer tramo de bloques libres consecutivos donde quepa el archivo. En la asignación enlazada, ocupa los primeros bloques libres que encuentra y registra en cada uno el puntero al siguiente bloque de la cadena. En la asignación indexada, cada archivo tiene uno o más bloques índice con los punteros a sus bloques de datos.

La simulación ocurre en tiempo real. Cada dos segundos se crea un archivo de tamaño aleatorio dentro del rango ingresado y se muestra dónde quedó guardado. A partir de los 30 segundos, cada cinco segundos se elimina un archivo elegido al azar y sus bloques quedan libres. También cada cinco segundos se accede a una posición lógica al azar de un archivo al azar: el programa localiza el bloque que la contiene según el mecanismo y muestra su ubicación física y la cantidad de accesos a disco necesarios para encontrarlo. La simulación termina cuando un archivo nuevo no cabe en el disco, o cuando el usuario presiona Ctrl+C. Al terminar se muestra un resumen con la tabla de archivos que quedaron en el disco.

## Compilación

Desde la raíz del repositorio, compilar con las opciones indicadas en la pauta:

```bash
gcc -Wall -Wextra -std=c17 main.c config.c disco.c asignacion.c contigua.c enlazada.c indexada.c simulacion.c -o simulador -lpthread
```

El código compila sin advertencias con estas opciones.

## Ejecución

```bash
./simulador [semilla]
```

La semilla es opcional y debe ser un entero entre 0 y 2 147 483 647. Con la misma semilla y la misma configuración, los tamaños de los archivos se repiten, lo que permite reproducir una ejecución. Si no se indica, se usa la hora actual. En ambos casos la semilla se muestra en el resumen de la configuración. Un argumento inválido o más de un argumento muestran la forma de uso y terminan el programa con el código `2`.

El programa solicita los siguientes datos. Se ingresa un valor por línea, en el orden indicado.

1. Tamaño del disco en MB.
2. Tamaño de cada bloque en KB.
3. Mecanismo de asignación. Se acepta el número (`1`, `2` o `3`) o el nombre (`contigua`, `enlazada` o `indexada`), sin importar mayúsculas.
4. Tamaño mínimo de los archivos en KB.
5. Tamaño máximo de los archivos en KB.

Después de mostrar el resumen de la configuración, el programa indica cada cuánto ocurren los eventos y comienza la simulación. Para terminarla antes, se presiona Ctrl+C.

Los datos también se pueden entregar desde un archivo o una tubería, por ejemplo:

```bash
printf '1\n16\ncontigua\n8\n64\n' | ./simulador 42
```

## Validación de parámetros

Si un valor es inválido, el programa explica el problema y vuelve a pedir el mismo dato, sin perder los valores ya ingresados. Se aplican las siguientes reglas.

- Todos los tamaños deben ser enteros positivos, escritos sin caracteres sobrantes. Se rechazan líneas vacías, textos, números con letras al final y líneas de más de 127 caracteres. Se permiten espacios antes y después del número.
- El bloque no puede ser más grande que el disco, ya que el disco debe tener al menos un bloque completo.
- El disco puede tener como máximo 1 048 576 bloques (`MAX_BLOQUES`), para que su representación en memoria sea razonable. Si con el tamaño de disco ingresado este límite exige bloques más grandes, el programa indica el tamaño mínimo de bloque antes de pedirlo.
- El tamaño máximo de los archivos debe ser mayor o igual que el mínimo.
- Tanto el tamaño mínimo como el máximo deben caber en el disco vacío con el mecanismo elegido. De lo contrario, la simulación terminaría con el primer archivo. El programa informa cuántos bloques necesitaría el archivo y cuántos tiene el disco.

Si la entrada termina antes de completar la configuración (por ejemplo, con Ctrl+D), el programa termina con el código de retorno `2`.

## Representación del disco

El disco se representa con la estructura `Disco`, que guarda la cantidad total de bloques, la cantidad de bloques libres, el tamaño de cada bloque en bytes y los siguientes arreglos, con una posición por bloque.

- `tipo` indica si el bloque está libre (`BLOQUE_LIBRE`), guarda datos (`BLOQUE_DATOS`) o es un bloque índice (`BLOQUE_INDICE`).
- `dueno` guarda el identificador del archivo que ocupa el bloque, o `0` si está libre. Los archivos se numeran desde `1`.
- `siguiente` solo existe en el modo enlazado y representa el puntero que cada bloque guarda al final de su espacio. Contiene el número del siguiente bloque de la cadena o `SIN_BLOQUE` en el último.
- `indice` solo existe en el modo indexado. Para cada bloque índice guarda su contenido (`BloqueIndice`): los punteros a los bloques de datos y el enlace al siguiente bloque índice. En los demás bloques vale `NULL`.

Los arreglos se reservan con `calloc()`, por lo que al comenzar todos los bloques quedan libres y sin dueño. Solo `disco_ocupar()` y `disco_liberar()` cambian el estado de un bloque, y ambas mantienen actualizado el contador de bloques libres.

Cada archivo se describe con la estructura `Archivo`, que corresponde a su entrada en el directorio: identificador, tamaño, primer bloque y cantidad de bloques de datos e índice. En la asignación contigua el primer bloque y la cantidad de bloques bastan para conocer todo el tramo. En la enlazada, el primer bloque permite recorrer la cadena siguiendo los punteros. En la indexada, el primer bloque es el primer bloque índice del archivo.

### Punteros entre bloques

Los punteros a otros bloques ocupan 4 bytes (`BYTES_PUNTERO`) y se representan con `uint32_t`. Como el disco tiene como máximo 1 048 576 bloques, un entero de 32 bits alcanza para numerarlos todos. El valor `SIN_BLOQUE` (`UINT32_MAX`) marca el fin de una cadena.

En el modo enlazado, cada bloque reserva 4 bytes para el puntero, por lo que el espacio útil de un bloque es su tamaño menos 4 bytes. La cantidad de bloques que necesita un archivo se calcula con ese espacio útil.

### Huecos libres

`disco_huecos()` recorre el disco y cuenta los huecos, es decir, los tramos de bloques libres consecutivos. También obtiene el largo del mayor hueco, que es el archivo contiguo más grande que se podría guardar en ese momento.

### Mapa del disco

Si el disco tiene como máximo 256 bloques, el programa muestra un mapa con una fila por cada 64 bloques. Cada fila comienza con el número de su primer bloque, y el mapa se muestra con sangría para separarlo del resto de los mensajes. Un punto representa un bloque libre y una letra mayúscula representa un bloque de datos del archivo con esa letra: el archivo 1 es `A`, el 2 es `B` y así sucesivamente. En el modo indexado, una letra minúscula representa un bloque índice del archivo con esa letra. Después del archivo 26 las letras se repiten.

```text
          mapa (. libre, letra = archivo dueño del bloque):
        0 ABBCCCDDEEEEFFFFGGGG............................................
```

## Asignación indexada

Cada bloque índice tiene espacio para `tamaño del bloque / 4` punteros. Por ejemplo, un bloque de 1 KB guarda 256 punteros y uno de 16 KB guarda 4096.

Si un archivo necesita más bloques de datos de los que caben en un solo bloque índice, se utiliza el esquema enlazado descrito por Silberschatz: la última entrada de cada bloque índice se reserva para el puntero al siguiente bloque índice del archivo, y las demás entradas apuntan a bloques de datos. Así, cada bloque índice apunta a lo más a `tamaño del bloque / 4 - 1` bloques de datos, y el último bloque índice guarda `SIN_BLOQUE` en su enlace.

La cantidad de bloques que necesita un archivo se calcula en dos pasos.

1. Bloques de datos: el tamaño del archivo dividido por el tamaño del bloque, redondeado hacia arriba.
2. Bloques índice: los bloques de datos divididos por los punteros a datos de cada bloque índice, redondeado hacia arriba.

El archivo se asigna solo si la suma de ambos no supera los bloques libres. Cada bloque índice ocupa el primer bloque libre disponible y sus bloques de datos ocupan los siguientes bloques libres. Igual que en la enlazada, los bloques no necesitan ser consecutivos.

Antes de tocar el disco se reserva la memoria para el contenido de todos los bloques índice. Si esa reserva falla, se libera lo reservado y se informa el error, por lo que el disco nunca queda con un archivo asignado a medias. En memoria solo se guardan las entradas usadas de cada bloque índice; las demás entradas existen en el disco simulado, pero no se utilizan.

Por ejemplo, con bloques de 1 KB cada bloque índice apunta a 255 bloques de datos. Un archivo de 300 KB necesita 300 bloques de datos y 2 bloques índice. En un disco vacío queda así:

```text
indice 0 -> datos 1..255 | indice 256 -> datos 257..301
```

## Simulación y eventos periódicos

La simulación se implementa con hilos POSIX que comparten la estructura `Simulacion`. Esta contiene la configuración, el disco, la tabla de archivos (el directorio), los contadores y las primitivas de sincronización.

- El **hilo creador** crea un archivo en `t = 0` y luego cada `INTERVALO_CREACION` segundos (2 s). El tamaño se elige al azar entre el mínimo y el máximo con `rand_r()`, usando la semilla de la configuración.
- El **hilo accesor** comienza en `t = 30 s` y luego accede a una posición lógica cada `INTERVALO_ACCESO` segundos (5 s), con su propia semilla (`seed + 2`).
- El **hilo eliminador** comienza en `t = INICIO_PERIODICOS` (30 s) y luego elimina un archivo cada `INTERVALO_ELIMINACION` segundos (5 s). El archivo se elige al azar entre los que existen en el disco, con una semilla propia (`seed + 1`). Si en ese momento no hay archivos, lo informa y espera al siguiente evento.
- El **hilo de señales** espera Ctrl+C y termina la simulación de forma ordenada.

### Exclusión mutua

Todo el estado compartido (el disco, la tabla de archivos, los contadores y el indicador de término) se protege con un único `pthread_mutex_t`. Cada evento se ejecuta completo con el mutex tomado, por lo que otro hilo nunca observa el disco a mitad de una asignación. Los mensajes de un evento también se imprimen con el mutex tomado, así que las líneas de dos eventos no se mezclan en la pantalla.

### Espera sin busy-waiting

Los hilos no usan `sleep()` ni revisan el reloj en un ciclo. Cada hilo calcula el instante absoluto de su próximo evento (inicio de la simulación + segundo del evento) y espera con `pthread_cond_timedwait()` sobre la variable de condición `cond_fin`. Mientras espera no consume CPU y libera el mutex.

Como el instante se calcula desde el inicio de la simulación y no desde el evento anterior, el tiempo que tarda cada evento no se acumula y los eventos no se desfasan. La variable de condición utiliza el reloj `CLOCK_MONOTONIC`, que no cambia si se ajusta la hora del sistema.

Cuando la simulación termina, `pthread_cond_broadcast()` despierta de inmediato a todos los hilos, sin esperar a que se cumpla su próximo evento. La espera se repite en un ciclo para tolerar despertares espurios.

Como los hilos son independientes, en los segundos que coinciden (30, 35, 40, ...) varios eventos ocurren en el mismo segundo y el orden entre ellos lo decide el planificador. Cada evento se ejecuta completo con el mutex tomado, así que el resultado siempre es consistente.

### Eliminación de archivos

Para eliminar un archivo, el programa primero muestra sus bloques y luego los libera según su mecanismo:

- **Contigua:** libera los bloques desde el inicio del tramo hasta el inicio más el largo. El tramo liberado queda como un hueco, que se une con los huecos vecinos si los hay.
- **Enlazada:** recorre la cadena desde el primer bloque. Antes de liberar cada bloque lee su puntero, porque al liberarlo se borra.
- **Indexada:** recorre los bloques índice del archivo. Por cada uno libera los bloques de datos a los que apunta, lee el enlace al siguiente bloque índice y luego libera el bloque índice, lo que también libera su contenido en memoria.

Después, el archivo se quita de la tabla de archivos y los archivos siguientes se desplazan una posición, de modo que la tabla se mantiene ordenada por número de archivo.

Las eliminaciones son las que generan huecos en el disco. En la contigua, estos huecos pueden ser más chicos que los archivos nuevos y producir fragmentación externa. En la enlazada y la indexada, los bloques liberados se reutilizan aunque no sean consecutivos, por lo que un mismo archivo puede quedar repartido, por ejemplo `cadena 5..6 -> 47..48 -> fin`.

### Acceso a una posición lógica

En cada acceso se elige un archivo al azar y una posición lógica al azar dentro de él, es decir, un byte entre `0` y el tamaño del archivo menos 1. Como un archivo puede medir más de 2 GB, la posición se obtiene combinando dos llamadas a `rand_r()`.

La posición se traduce primero a un bloque lógico y a un desplazamiento dentro de ese bloque:

```text
bloque logico  = posicion / bytes de datos por bloque
desplazamiento = posicion % bytes de datos por bloque
```

En la contigua y la indexada cada bloque guarda tantos bytes de datos como su tamaño. En la enlazada guarda 4 bytes menos, porque el final del bloque contiene el puntero al siguiente.

Luego se localiza el bloque físico según el mecanismo, recorriendo las mismas estructuras que usa el disco simulado. Se considera que ningún bloque está en memoria, por lo que cada bloque que se lee cuenta como un acceso a disco.

- **Contigua:** el bloque físico se calcula directamente como `inicio del tramo + bloque logico`. Solo se lee el bloque de datos: **1 acceso**.
- **Enlazada:** el puntero al siguiente bloque está dentro de cada bloque, así que hay que leer la cadena desde el primer bloque hasta llegar al bloque lógico pedido. Para el bloque lógico `k` se leen `k + 1` bloques: **k + 1 accesos**.
- **Indexada:** con `p` punteros a datos por bloque índice, el puntero buscado está en el bloque índice número `k / p` del archivo, en la entrada `k % p`. Se lee el primer bloque índice, se siguen los enlaces hasta el bloque índice correcto y luego se lee el bloque de datos: **k / p + 2 accesos**. Si el archivo tiene un solo bloque índice, son siempre 2 accesos.

Finalmente se calcula la ubicación física como el byte del disco `bloque fisico * tamaño del bloque + desplazamiento`, ya que los datos de cada bloque comienzan al inicio del bloque.

Cada acceso suma su cantidad de bloques leídos a los contadores de la simulación, con los que se calcula el promedio y el máximo de accesos.

### Término de la simulación

Antes de asignar un archivo se reserva su lugar en la tabla de archivos. Luego el archivo se asigna con el mecanismo elegido. Si no cabe, el programa informa el motivo y termina la simulación:

- **Sin espacio:** el archivo necesita más bloques que los bloques libres del disco. Puede ocurrir con cualquier mecanismo. En la indexada se cuentan también los bloques índice.
- **Fragmentación externa:** solo en la contigua. Hay bloques libres suficientes, pero ningún hueco es lo bastante grande para el archivo.

En ambos casos se guarda el archivo rechazado y el estado de los huecos en ese momento, para mostrarlos en el resumen.

### Manejo de Ctrl+C

SIGINT se bloquea con `pthread_sigmask()` antes de crear los hilos, por lo que todos la heredan bloqueada. Un hilo dedicado la recibe con `sigwait()`. Así, la señal se atiende como un evento normal del programa, fuera de un manejador asíncrono, y puede usar el mutex y la variable de condición sin riesgo.

Al recibir Ctrl+C, el hilo de señales marca el término de la simulación y despierta a los demás hilos. Cuando todos terminan, el programa muestra el resumen igual que en un término normal.

Si nadie presiona Ctrl+C, el hilo principal cancela el hilo de señales con `pthread_cancel()`, ya que `sigwait()` es un punto de cancelación. Mientras atiende la señal, el hilo de señales desactiva su cancelación para no terminar con el mutex tomado. SIGINT queda bloqueada hasta el final del programa, de modo que un segundo Ctrl+C no corta el resumen.

## Organización del código

El código se separa en módulos, de forma que cada mecanismo de asignación queda en su propio archivo.

- `main.c` contiene el punto de entrada del programa. Lee la semilla y la configuración, inicia la simulación, muestra el resumen y libera los recursos.
- `config.c` y `config.h` definen los parámetros del programa (`Config`) y los mecanismos disponibles (`Mecanismo`). Implementan la lectura y validación de los datos ingresados.
- `disco.c` y `disco.h` definen la representación del disco (`Disco`), el estado de cada bloque, la búsqueda de bloques libres, el conteo de huecos y el mapa del disco.
- `asignacion.c` y `asignacion.h` definen la estructura `Archivo`, los resultados posibles de una asignación, el cálculo de bloques necesarios y las funciones que eligen el mecanismo correspondiente.
- `contigua.c` implementa la asignación contigua.
- `enlazada.c` implementa la asignación enlazada.
- `indexada.c` implementa la asignación indexada.
- `simulacion.c` y `simulacion.h` definen el estado compartido de la simulación (`Simulacion`) e implementan los hilos, los eventos periódicos, el término y el resumen.

## Funciones implementadas

- `leer_linea()` muestra un mensaje, lee una línea de la entrada y quita los espacios del inicio y del final. Descarta completa una línea demasiado larga.
- `texto_a_entero()` convierte un texto a entero mediante `strtoll()` y rechaza valores vacíos, no numéricos, con caracteres sobrantes o fuera del rango pedido.
- `pedir_entero()` repite la pregunta hasta obtener un entero válido dentro de un rango.
- `pedir_mecanismo()` muestra los mecanismos disponibles y acepta su número o su nombre.
- `pedir_tamano_archivo()` pide un tamaño de archivo y comprueba que quepa en el disco vacío.
- `config_leer()` solicita todos los parámetros en orden y calcula la cantidad de bloques completos del disco.
- `config_leer_seed()` convierte el argumento de la línea de comandos en una semilla válida.
- `mecanismo_nombre()` entrega el nombre de un mecanismo.
- `config_mostrar()` muestra el resumen de la configuración: tamaño del disco, cantidad y tamaño de los bloques, mecanismo, rango de tamaños de los archivos y semilla.
- `disco_crear()` reserva los arreglos `tipo` y `dueno`, el arreglo `siguiente` en el modo enlazado y el arreglo `indice` en el modo indexado. Deja todos los bloques libres.
- `disco_destruir()` libera la memoria del disco, incluido el contenido de los bloques índice de los archivos que siguen en él.
- `disco_ocupar()` marca un bloque como ocupado por un archivo e indica si guarda datos o es un bloque índice.
- `disco_liberar()` marca un bloque como libre, borra su puntero y, si era un bloque índice, libera su contenido.
- `disco_buscar_libre()` entrega el primer bloque libre a partir de una posición.
- `disco_huecos()` cuenta los bloques libres, los huecos y el largo del mayor hueco.
- `disco_simbolo()` entrega la letra con que se dibuja un bloque en el mapa.
- `disco_mostrar_mapa()` dibuja el estado de cada bloque si el disco es pequeño.
- `calcular_bloques()` divide el tamaño del archivo en bytes por el espacio útil de cada bloque y redondea hacia arriba.
- `bytes_utiles_bloque()` entrega el espacio de un bloque disponible para datos. En la enlazada descuenta el puntero.
- `datos_por_indice()` entrega los punteros a datos que caben en un bloque índice, descontando el enlace.
- `calcular_necesidad()` calcula por separado los bloques de datos y los bloques índice que necesita un archivo.
- `bloques_necesarios()` calcula el total de bloques que ocupa un archivo según el mecanismo.
- `asignar_archivo()` calcula los bloques del archivo y llama a la función de asignación del mecanismo elegido.
- `localizar_posicion()` calcula el bloque lógico y el desplazamiento de una posición, llama a la función de localización del mecanismo elegido y calcula la dirección física.
- `contigua_localizar()` calcula el bloque físico desde el inicio del tramo con un solo acceso.
- `enlazada_localizar()` sigue los punteros de la cadena hasta el bloque lógico pedido y cuenta cada bloque leído.
- `indexada_localizar()` sigue los enlaces entre bloques índice hasta el que contiene la entrada buscada y lee el bloque de datos al que apunta.
- `mostrar_bloques()` llama a la función que muestra los bloques de un archivo según el mecanismo.
- `secuencia_iniciar()`, `secuencia_agregar()` y `secuencia_terminar()` imprimen una lista de bloques y agrupan los consecutivos con la forma `inicio..fin`. Por ejemplo, `0..3 -> 7 -> fin` representa la cadena `0 -> 1 -> 2 -> 3 -> 7 -> fin`.
- `contigua_asignar()` busca el primer tramo libre donde cabe el archivo (primer ajuste) y ocupa sus bloques. Si hay suficientes bloques libres pero ningún tramo alcanza, informa que falta un hueco contiguo.
- `contigua_mostrar()` muestra el inicio y el largo del tramo del archivo.
- `enlazada_asignar()` comprueba que haya suficientes bloques libres, ocupa los primeros que encuentra y guarda en cada uno el puntero al siguiente.
- `enlazada_mostrar()` parte del primer bloque y sigue los punteros hasta llegar al fin de la cadena.
- `indexada_asignar()` reserva el contenido de los bloques índice, ocupa cada bloque índice y sus bloques de datos y enlaza los bloques índice entre sí.
- `contigua_liberar()`, `enlazada_liberar()` e `indexada_liberar()` liberan todos los bloques de un archivo según su mecanismo.
- `liberar_archivo()` llama a la función de liberación del mecanismo elegido.
- `liberar_reservados()` libera los bloques índice reservados en memoria si la reserva falla a mitad de camino.
- `indexada_mostrar()` recorre los bloques índice del archivo y muestra los bloques de datos a los que apunta cada uno.
- `uso()` muestra la forma correcta de invocar el programa.
- `simulacion_iniciar()` crea el disco, la tabla de archivos, el mutex y la variable de condición con reloj monótono. Si algún paso falla, libera lo que alcanzó a crear.
- `simulacion_ejecutar()` bloquea SIGINT, registra el instante de inicio, crea el hilo de señales y los hilos de eventos, y espera a que terminen.
- `simulacion_mostrar_resumen()` muestra el motivo de término, la duración, el archivo rechazado, los archivos creados y la tabla de archivos con sus bloques.
- `simulacion_destruir()` destruye el mutex y la variable de condición y libera la tabla de archivos y el disco.
- `instante()` calcula el instante absoluto en que comienza un segundo de la simulación.
- `segundos_transcurridos()` calcula cuántos segundos de simulación pasaron desde el inicio.
- `esperar_hasta()` espera con `pthread_cond_timedwait()` hasta un segundo de la simulación o hasta que la simulación termine.
- `terminar()` registra el motivo y el segundo de término y despierta a todos los hilos con `pthread_cond_broadcast()`. Solo cuenta el primer motivo.
- `asegurar_capacidad()` duplica el tamaño de la tabla de archivos con `realloc()` cuando se llena.
- `mostrar_estado_disco()` muestra los bloques ocupados, los bloques libres, los huecos, el mayor hueco y el mapa.
- `quitar_archivo()` quita un archivo de la tabla y desplaza los siguientes para mantener el orden.
- `evento_eliminar()` elige un archivo al azar, muestra sus bloques, los libera y lo quita de la tabla.
- `hilo_eliminador()` elimina un archivo cada 5 segundos a partir de los 30 segundos.
- `aleatorio_hasta()` entrega un entero aleatorio de 62 bits menor que un límite.
- `evento_acceder()` elige un archivo y una posición lógica al azar, la localiza, muestra la ubicación física y los accesos, y actualiza los contadores.
- `hilo_accesor()` accede a una posición lógica cada 5 segundos a partir de los 30 segundos.
- `evento_crear()` elige el tamaño del archivo, lo asigna y lo agrega a la tabla. Si no cabe, informa el motivo y termina la simulación.
- `hilo_creador()` crea un archivo cada 2 segundos.
- `hilo_senales()` espera Ctrl+C con `sigwait()` y termina la simulación.
- `texto_razon()` entrega el texto que describe el motivo de término.

## Mensajes de salida

Cada evento comienza con el segundo de la simulación en que ocurre. Las líneas siguientes del evento se muestran con sangría.

`CREAR` indica la creación de un archivo: su número, su letra en el mapa, su tamaño y los bloques que necesita. Si el archivo cabe, se muestran sus bloques según el mecanismo, el estado del disco y el mapa. Si no cabe, se indica el motivo.

```text
[t= 10s] CREAR archivo 6 (F) de 60 KB: 4 bloques de datos
          bloques: inicio 12, largo 4 (bloques 12..15)
          disco: 16/64 bloques ocupados | libres: 48 | huecos: 1 | mayor hueco: 48
          mapa (. libre, letra = archivo dueño del bloque):
        0 ABBCCCDDEEEEFFFF................................................
```

Los bloques de cada archivo se muestran según la información que guarda su mecanismo:

- Contigua: `inicio 12, largo 4 (bloques 12..15)`.
- Enlazada: `cadena 0..1 -> 5 -> fin`, recorriendo los punteros desde el primer bloque.
- Indexada: `indice 2 -> datos 3..4`, recorriendo los bloques índice del archivo.

`ELIMINAR` indica la eliminación de un archivo: su número, su letra, su tamaño, la cantidad de bloques que libera y cuáles son. Luego se muestra el estado del disco y el mapa. Si no hay archivos, se indica con `ELIMINAR: no hay archivos en el disco`.

```text
[t= 35s] ELIMINAR archivo 6 (F) de 60 KB: libera 4 bloques
          bloques: inicio 12, largo 4 (bloques 12..15)
          disco: 43/64 bloques ocupados | libres: 21 | huecos: 3 | mayor hueco: 15
          mapa (. libre, letra = archivo dueño del bloque):
        0 ABBQ..DDEEEE....GGGGHHHHIJJJKLLMMMNNNNOOOPPPPRRRR...............
```

`ACCESO` indica un acceso a una posición lógica: el archivo, la posición, el bloque lógico y el desplazamiento, el recorrido realizado para encontrar el bloque, su ubicación física y la cantidad de accesos a disco. El recorrido muestra los bloques leídos según el mecanismo:

```text
[t= 30s] ACCESO archivo 5 (E), posicion logica 124501 (de 0 a 177151)
          bloque logico 122, desplazamiento 61 (1020 bytes de datos por bloque)
          recorrido: 643..765 (siguiendo los punteros desde el primer bloque)
          ubicacion fisica: bloque 765, byte 783421 del disco
          accesos a disco: 123
```

En la contigua el recorrido es, por ejemplo, `inicio 637 + bloque logico 121 = bloque 758 (calculo directo)`, y en la indexada `indice 6123 -> indice 6379 -> indice 6635 [entrada 92] -> datos 6728`.

`Ctrl+C recibido` indica que el usuario interrumpió la simulación.

Al terminar se muestra el motivo de término, la duración, el archivo que no cupo (si corresponde), la cantidad de archivos creados, eliminados y en disco, la cantidad de accesos con su promedio y máximo de bloques leídos, la tabla de archivos con los bloques de cada uno (hasta 40 archivos) y el mapa final.

## Pruebas de ejecución

Las pruebas de la simulación se hicieron con la semilla 42, un disco de 1 MB, bloques de 16 KB y archivos de 8 a 64 KB. Como en los segundos 30, 40, 50, ... la creación y la eliminación ocurren en el mismo segundo y el orden entre ellas lo decide el planificador, los resultados exactos pueden variar levemente entre ejecuciones con la misma semilla.

- **Contigua:** en `t = 35 s` se eliminó el archivo 6, que ocupaba los bloques 12 a 15, y en `t = 36 s` el archivo 19 reutilizó exactamente ese hueco. La simulación terminó en `t = 54 s` por fragmentación externa: el archivo 28 necesitaba 2 bloques y había 2 libres, pero en huecos separados de 1 bloque.
- **Enlazada:** después de las eliminaciones, los archivos nuevos ocuparon los bloques liberados aunque no fueran consecutivos, por ejemplo `cadena 5..6 -> 47..48 -> fin`. La simulación terminó por falta de espacio. En la enlazada el archivo 1, de 16 KB, ocupa 2 bloques, porque cada bloque guarda solo 16 380 bytes de datos.
- **Indexada:** también reutilizó bloques sueltos, por ejemplo `indice 7 -> datos 8, 61..63`, y terminó por falta de espacio contando el bloque índice del archivo rechazado.

Para probar el acceso se usó un disco de 4 MB con bloques de 1 KB y archivos de 8 a 300 KB, con la semilla 42, para que la simulación alcance los 30 segundos. Los resultados se comprobaron a mano:

- **Contigua:** la posición 124 501 del archivo 5, que comienza en el bloque 637, está en el bloque lógico 121 (124 501 / 1024) con desplazamiento 597. Por lo tanto está en el bloque físico 758 y en el byte `758 * 1024 + 597 = 776 789` del disco. Todos los accesos de la ejecución necesitaron 1 lectura.
- **Enlazada:** la misma posición está en el bloque lógico 122 (124 501 / 1020) con desplazamiento 61, porque cada bloque guarda 1020 bytes de datos. La cadena se recorrió por los bloques 643 a 765, con 123 accesos. El promedio de la ejecución fue 73,5 accesos, con un máximo de 140.
- **Indexada:** con un bloque índice se necesitaron siempre 2 accesos. Con un disco de 8 MB, archivos de 200 a 900 KB y la semilla 3 se probó un archivo con tres bloques índice: el bloque lógico 602 está en el tercer bloque índice (602 / 255 = 2), entrada 92, y se necesitaron 4 accesos.

Para probar Ctrl+C se ejecutó el programa compilado normalmente con un disco de 100 MB y bloques de 4 KB, y se envió SIGINT a los 5 segundos. Se crearon los archivos de `t = 0`, `t = 2` y `t = 4` s, el programa informó la interrupción en `t = 5 s`, mostró el resumen y terminó con el código `0`. En la misma prueba se comprobó que los archivos se crean cada 2 segundos de tiempo real.

Se verificó con `valgrind --leak-check=full` que, con los tres mecanismos, la simulación no deja memoria sin liberar ni errores de memoria. Para ejercitar muchas eliminaciones se usó un disco de 1 MB con bloques de 4 KB y archivos de 1 a 40 KB, con el que se eliminaron entre 17 y 22 archivos por ejecución.

Límites de capacidad comprobados con la validación de parámetros:

- En un disco de 1 MB con bloques de 1 KB y asignación indexada, un archivo de 1020 KB necesita 1020 bloques de datos y 4 bloques índice, y ocupa exactamente los 1024 bloques. Un archivo de 1024 KB necesitaría 1029 bloques, por lo que el programa vuelve a pedir el tamaño máximo.
- En un disco de 1 MB con bloques de 8 KB y asignación enlazada, cada bloque guarda 8188 bytes de datos, por lo que un archivo de 1023 KB ocupa los 128 bloques. Para un archivo de 1024 KB el programa informa que necesita 129 bloques y vuelve a pedir el valor.

Para probar la validación se ingresaron textos, ceros, números negativos, números con letras, líneas vacías y una línea de 300 caracteres. En todos los casos el programa explicó el error y volvió a pedir el dato. También se probó un disco de 8192 MB: el programa exigió bloques de al menos 8 KB para no superar el máximo de bloques. Con un tamaño máximo de archivo de 2000 KB en un disco de 64 bloques, el programa indicó que el archivo necesita 126 bloques y volvió a pedir el valor.

## Códigos de retorno

- `0` indica que la simulación terminó y se mostró el resumen, ya sea porque un archivo no cupo o porque el usuario presionó Ctrl+C.
- `1` indica un error durante la ejecución, por ejemplo si no se pudo reservar memoria o crear un hilo.
- `2` indica que la semilla es inválida o que la entrada terminó antes de completar la configuración.

## Avances

- **Configuración inicial del simulador.** Se incorporó la lectura y validación de parámetros, el cálculo de bloques completos y la documentación de compilación y ejecución.
- **Representación del disco y asignación contigua.** Se incorporó el registro de bloques libres y ocupados y la búsqueda del primer tramo libre donde cabe un archivo.
- **Asignación enlazada.** Se incorporó la cadena de bloques, el descuento de 8 bytes por enlace y la comprobación de espacio libre antes de asignar el archivo.
- **Separación en módulos.** El código se dividió en archivos según su responsabilidad, se reemplazaron los identificadores con `ñ` por nombres ASCII (por ejemplo, `tamano_kb`) para no depender de que el compilador acepte caracteres UTF-8 en identificadores, y la compilación se ajustó a las opciones exactas de la pauta.
- **Validación de parámetros.** Cada dato se vuelve a pedir hasta que sea válido, el mecanismo se acepta por número o por nombre, se limita la cantidad de bloques del disco y se comprueba que los archivos del rango quepan en el disco vacío.
- **Representación del disco.** Cada bloque registra su tipo y el archivo al que pertenece, los punteros pasaron a ocupar 4 bytes, se agregó el conteo de huecos libres y el mapa del disco, y la asignación contigua distingue la falta de espacio de la falta de un hueco contiguo.
- **Asignación indexada.** Se incorporaron los bloques índice con punteros de 4 bytes, el esquema enlazado para archivos que no caben en un solo bloque índice y su representación en el mapa del disco.
- **Simulación y creación periódica.** Se incorporaron los hilos de la simulación, la creación de un archivo cada 2 segundos con espera pasiva, la tabla de archivos, el término cuando un archivo no cabe, el manejo de Ctrl+C y la semilla opcional.
- **Eliminación periódica.** Se incorporó la liberación de bloques para los tres mecanismos y el hilo que, desde los 30 segundos, elimina un archivo al azar cada 5 segundos.
- **Acceso lógico.** Se incorporó el hilo que, desde los 30 segundos, accede cada 5 segundos a una posición lógica al azar, la localiza según el mecanismo, muestra su ubicación física y cuenta los accesos a disco necesarios.
