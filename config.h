#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

// Cantidad maxima de bloques que se representan en memoria
#define MAX_BLOQUES 1048576

// Mecanismos de asignacion disponibles
typedef enum {
    CONTIGUA = 1,
    ENLAZADA = 2,
    INDEXADA = 3
} Mecanismo;

typedef struct {
    int       disco_mb;      // tamaño del disco
    int       bloque_kb;     // tamaño de cada bloque
    Mecanismo mecanismo;     // mecanismo de asignacion
    int       minimo_kb;     // tamaño minimo de los archivos
    int       maximo_kb;     // tamaño maximo de los archivos
    long long total_bloques; // bloques completos que caben en el disco
    unsigned int seed;       // semilla de los valores aleatorios
} Config;

// Pide los parametros por la entrada estandar. Si un valor es invalido,
// explica el problema y lo vuelve a pedir. Retorna false si la entrada termina.
bool config_leer(Config *cfg);

// Convierte el texto a una semilla entre 0 e INT_MAX.
// Retorna false si el texto no es un entero valido.
bool config_leer_seed(const char *texto, unsigned int *seed);

// Entrega el nombre de un mecanismo
const char *mecanismo_nombre(Mecanismo m);

// Muestra la configuracion utilizada
void config_mostrar(const Config *cfg);

#endif
