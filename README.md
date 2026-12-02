# Simulador de asignación de archivos

Tarea 3 de Sistemas Operativos.

## Descripción

El objetivo del programa es simular en C tres mecanismos de asignación de archivos en disco: contigua, enlazada e indexada.

El programa lee y valida la configuración ingresada por el usuario. Luego calcula la cantidad de bloques completos que caben en el disco usando la equivalencia de 1 MB a 1024 KB.

Los bloques se numeran desde cero. Para cada bloque el disco registra si está libre, si guarda datos o si es un bloque índice, y a qué archivo pertenece. Así se puede saber en todo momento qué bloques ocupa cada archivo y dónde están.

En la asignación contigua, el programa busca el primer tramo de bloques libres consecutivos donde quepa el archivo. En la asignación enlazada, ocupa los primeros bloques libres que encuentra y registra en cada uno el puntero al siguiente bloque de la cadena.

## Compilación

Desde la raíz del repositorio, compilar con las opciones indicadas en la pauta:

```bash
gcc -Wall -Wextra -std=c17 main.c config.c disco.c asignacion.c contigua.c enlazada.c -o simulador -lpthread
```

El código compila sin advertencias con estas opciones.

## Ejecución

```bash
./simulador
```

El programa solicita los siguientes datos. Se ingresa un valor por línea, en el orden indicado.

1. Tamaño del disco en MB.
2. Tamaño de cada bloque en KB.
3. Mecanismo de asignación. Se acepta el número (`1`, `2` o `3`) o el nombre (`contigua`, `enlazada` o `indexada`), sin importar mayúsculas.
4. Tamaño mínimo de los archivos en KB.
5. Tamaño máximo de los archivos en KB.

Las opciones contigua y enlazada prueban la asignación con un archivo del tamaño máximo ingresado. La opción indexada muestra el resumen de la configuración.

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

Los arreglos se reservan con `calloc()`, por lo que al comenzar todos los bloques quedan libres y sin dueño. Solo `disco_ocupar()` y `disco_liberar()` cambian el estado de un bloque, y ambas mantienen actualizado el contador de bloques libres.

Cada archivo se describe con la estructura `Archivo`, que corresponde a su entrada en el directorio: identificador, tamaño, primer bloque y cantidad de bloques de datos e índice. En la asignación contigua el primer bloque y la cantidad de bloques bastan para conocer todo el tramo. En la enlazada, el primer bloque permite recorrer la cadena siguiendo los punteros.

### Punteros entre bloques

Los punteros a otros bloques ocupan 4 bytes (`BYTES_PUNTERO`) y se representan con `uint32_t`. Como el disco tiene como máximo 1 048 576 bloques, un entero de 32 bits alcanza para numerarlos todos. El valor `SIN_BLOQUE` (`UINT32_MAX`) marca el fin de una cadena.

En el modo enlazado, cada bloque reserva 4 bytes para el puntero, por lo que el espacio útil de un bloque es su tamaño menos 4 bytes. La cantidad de bloques que necesita un archivo se calcula con ese espacio útil.

### Huecos libres

`disco_huecos()` recorre el disco y cuenta los huecos, es decir, los tramos de bloques libres consecutivos. También obtiene el largo del mayor hueco, que es el archivo contiguo más grande que se podría guardar en ese momento.

### Mapa del disco

Si el disco tiene como máximo 256 bloques, el programa muestra un mapa con una fila por cada 64 bloques. Cada fila comienza con el número de su primer bloque, y el mapa se muestra con sangría para separarlo del resto de los mensajes. Un punto representa un bloque libre y una letra mayúscula representa un bloque de datos del archivo con esa letra: el archivo 1 es `A`, el 2 es `B` y así sucesivamente. Después del archivo 26 las letras se repiten.

```text
          mapa (. libre, letra = archivo dueño del bloque):
        0 AAAA............................................................
```

## Organización del código

El código se separa en módulos, de forma que cada mecanismo de asignación queda en su propio archivo.

- `main.c` contiene el punto de entrada del programa. Lee la configuración, crea el disco y ejecuta la prueba correspondiente al mecanismo elegido.
- `config.c` y `config.h` definen los parámetros del programa (`Config`) y los mecanismos disponibles (`Mecanismo`). Implementan la lectura y validación de los datos ingresados.
- `disco.c` y `disco.h` definen la representación del disco (`Disco`), el estado de cada bloque, la búsqueda de bloques libres, el conteo de huecos y el mapa del disco.
- `asignacion.c` y `asignacion.h` definen la estructura `Archivo`, los resultados posibles de una asignación, el cálculo de bloques necesarios y las funciones que eligen el mecanismo correspondiente.
- `contigua.c` implementa la asignación contigua.
- `enlazada.c` implementa la asignación enlazada.

## Funciones implementadas

- `leer_linea()` muestra un mensaje, lee una línea de la entrada y quita los espacios del inicio y del final. Descarta completa una línea demasiado larga.
- `texto_a_entero()` convierte un texto a entero mediante `strtoll()` y rechaza valores vacíos, no numéricos, con caracteres sobrantes o fuera del rango pedido.
- `pedir_entero()` repite la pregunta hasta obtener un entero válido dentro de un rango.
- `pedir_mecanismo()` muestra los mecanismos disponibles y acepta su número o su nombre.
- `pedir_tamano_archivo()` pide un tamaño de archivo y comprueba que quepa en el disco vacío.
- `config_leer()` solicita todos los parámetros en orden y calcula la cantidad de bloques completos del disco.
- `mecanismo_nombre()` entrega el nombre de un mecanismo.
- `config_mostrar()` muestra el resumen de la configuración: tamaño del disco, cantidad y tamaño de los bloques, mecanismo y rango de tamaños de los archivos.
- `disco_crear()` reserva los arreglos `tipo` y `dueno` y, en el modo enlazado, el arreglo `siguiente`. Deja todos los bloques libres.
- `disco_destruir()` libera la memoria del disco.
- `disco_ocupar()` marca un bloque como ocupado por un archivo e indica si guarda datos o es un bloque índice.
- `disco_liberar()` marca un bloque como libre y borra su puntero.
- `disco_buscar_libre()` entrega el primer bloque libre a partir de una posición.
- `disco_huecos()` cuenta los bloques libres, los huecos y el largo del mayor hueco.
- `disco_simbolo()` entrega la letra con que se dibuja un bloque en el mapa.
- `disco_mostrar_mapa()` dibuja el estado de cada bloque si el disco es pequeño.
- `calcular_bloques()` divide el tamaño del archivo en bytes por el espacio útil de cada bloque y redondea hacia arriba.
- `bytes_utiles_bloque()` entrega el espacio de un bloque disponible para datos. En la enlazada descuenta el puntero.
- `bloques_necesarios()` calcula los bloques que ocupa un archivo según el mecanismo.
- `asignar_archivo()` calcula los bloques del archivo y llama a la función de asignación del mecanismo elegido.
- `mostrar_bloques()` llama a la función que muestra los bloques de un archivo según el mecanismo.
- `secuencia_iniciar()`, `secuencia_agregar()` y `secuencia_terminar()` imprimen una lista de bloques y agrupan los consecutivos con la forma `inicio..fin`. Por ejemplo, `0..3 -> 7 -> fin` representa la cadena `0 -> 1 -> 2 -> 3 -> 7 -> fin`.
- `contigua_asignar()` busca el primer tramo libre donde cabe el archivo (primer ajuste) y ocupa sus bloques. Si hay suficientes bloques libres pero ningún tramo alcanza, informa que falta un hueco contiguo.
- `contigua_mostrar()` muestra el inicio y el largo del tramo del archivo.
- `enlazada_asignar()` comprueba que haya suficientes bloques libres, ocupa los primeros que encuentra y guarda en cada uno el puntero al siguiente.
- `enlazada_mostrar()` parte del primer bloque y sigue los punteros hasta llegar al fin de la cadena.

## Pruebas de ejecución

Se configura un disco de 1 MB, con bloques de 16 KB y archivos de 8 a 64 KB. Con el mecanismo contiguo, el archivo de prueba de 64 KB ocupa los bloques del 0 al 3 y queda un solo hueco de 60 bloques.

Con el mecanismo enlazado, cada bloque guarda 16 380 bytes de datos, por lo que el mismo archivo necesita 5 bloques.

```text
archivo de prueba: 64 KB en 5 bloques
bloques: cadena 0..4 -> fin
bloques libres: 59 | huecos: 1 | mayor hueco: 59 bloques
          mapa (. libre, letra = archivo dueño del bloque):
        0 AAAAA...........................................................
```

Para probar el límite de capacidad en modo enlazado, se configura un disco de 1 MB con bloques de 8 KB. Con 4 bytes de puntero, cada bloque guarda 8188 bytes de datos, por lo que un archivo de 1023 KB ocupa los 128 bloques disponibles. Si el tamaño máximo se cambia a 1024 KB, el programa informa que el archivo necesita 129 bloques y vuelve a pedir el valor.

Para probar la validación se ingresaron textos, ceros, números negativos, números con letras, líneas vacías y una línea de 300 caracteres. En todos los casos el programa explicó el error y volvió a pedir el dato. También se probó un disco de 8192 MB: el programa exigió bloques de al menos 8 KB para no superar el máximo de bloques. Con un tamaño máximo de archivo de 2000 KB en un disco de 64 bloques, el programa indicó que el archivo necesita 126 bloques y volvió a pedir el valor.

## Códigos de retorno

- `0` indica que la ejecución terminó correctamente.
- `1` indica un error durante la ejecución, por ejemplo si no se pudo reservar la memoria del disco.
- `2` indica que la entrada terminó antes de completar la configuración.

## Avances

- **Configuración inicial del simulador.** Se incorporó la lectura y validación de parámetros, el cálculo de bloques completos y la documentación de compilación y ejecución.
- **Representación del disco y asignación contigua.** Se incorporó el registro de bloques libres y ocupados y la búsqueda del primer tramo libre donde cabe un archivo.
- **Asignación enlazada.** Se incorporó la cadena de bloques, el descuento de 8 bytes por enlace y la comprobación de espacio libre antes de asignar el archivo.
- **Separación en módulos.** El código se dividió en archivos según su responsabilidad, se reemplazaron los identificadores con `ñ` por nombres ASCII (por ejemplo, `tamano_kb`) para no depender de que el compilador acepte caracteres UTF-8 en identificadores, y la compilación se ajustó a las opciones exactas de la pauta.
- **Validación de parámetros.** Cada dato se vuelve a pedir hasta que sea válido, el mecanismo se acepta por número o por nombre, se limita la cantidad de bloques del disco y se comprueba que los archivos del rango quepan en el disco vacío.
- **Representación del disco.** Cada bloque registra su tipo y el archivo al que pertenece, los punteros pasaron a ocupar 4 bytes, se agregó el conteo de huecos libres y el mapa del disco, y la asignación contigua distingue la falta de espacio de la falta de un hueco contiguo.
