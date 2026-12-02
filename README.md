# Simulador de asignación de archivos

Tarea 3 de Sistemas Operativos.

## Descripción

El objetivo del programa es simular en C tres mecanismos de asignación de archivos en disco: contigua, enlazada e indexada.

El programa lee y valida la configuración ingresada por el usuario. Luego calcula la cantidad de bloques completos que caben en el disco usando la equivalencia de 1 MB a 1024 KB.

Los bloques se numeran desde cero. El disco se representa mediante un arreglo que registra cuáles bloques están libres y cuáles están ocupados.

En la asignación contigua, el programa busca el primer tramo de bloques libres consecutivos donde quepa el archivo. En la asignación enlazada, ocupa los primeros bloques libres que encuentra y registra el enlace al siguiente bloque de la cadena.

En el modo enlazado, cada bloque reserva 8 bytes para una referencia de tipo `uint64_t`. El último bloque usa ese espacio para guardar `UINT64_MAX` como marca de fin. La cantidad de bloques que necesita un archivo se calcula con el espacio útil de cada bloque.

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

## Organización del código

El código se separa en módulos, de forma que cada mecanismo de asignación queda en su propio archivo.

- `main.c` contiene el punto de entrada del programa. Lee la configuración, crea el disco y ejecuta la prueba correspondiente al mecanismo elegido.
- `config.c` y `config.h` definen los parámetros del programa (`Config`) y los mecanismos disponibles (`Mecanismo`). Implementan la lectura y validación de los datos ingresados.
- `disco.c` y `disco.h` definen la representación del disco (`Disco`) y la reserva y liberación de su memoria.
- `asignacion.c` y `asignacion.h` definen la estructura `Archivo`, el cálculo de bloques necesarios y las funciones de cada mecanismo.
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
- `disco_crear()` reserva el arreglo de bloques ocupados y, en el modo enlazado, el arreglo de referencias al siguiente bloque. `calloc()` deja todos los bloques libres.
- `disco_destruir()` libera la memoria del disco.
- `calcular_bloques()` divide el tamaño del archivo en bytes por el espacio útil de cada bloque y redondea hacia arriba.
- `bloques_necesarios()` calcula los bloques que ocupa un archivo según el mecanismo. En la enlazada descuenta el puntero de cada bloque.
- `asignar_contiguo()` busca y ocupa el primer tramo libre donde cabe el archivo.
- `asignar_enlazado()` comprueba que haya suficientes bloques libres y los conecta en una cadena.
- `mostrar_cadena()` parte del bloque inicial y sigue las referencias hasta llegar al fin de la cadena.

## Pruebas de ejecución

Se configura un disco de 1 MB, con bloques de 16 KB y archivos de 8 a 64 KB. Con la opción `1`, el archivo de 64 KB ocupa los bloques del 0 al 3 y quedan 60 bloques libres.

Con la opción `2`, la asignación muestra el siguiente resultado.

```text
archivo de prueba: 64 kb
bloques asignados: 5
cadena de bloques: 0 -> 1 -> 2 -> 3 -> 4 -> fin
bloques libres: 59
```

Para probar el límite de capacidad en modo enlazado, se configura un disco de 1 MB con bloques de 8 KB. Un archivo de 1023 KB ocupa los 128 bloques disponibles. Si el tamaño máximo se cambia a 1024 KB, el programa informa que el archivo no cabe.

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
