#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

// Mecanismos de asignacion disponibles
typedef enum {
    CONTIGUA = 1,
    ENLAZADA = 2,
    INDEXADA = 3
} Mecanismo;

typedef struct {
    int       disco_mb;    // tamaño del disco
    int       bloque_kb;   // tamaño de cada bloque
    Mecanismo mecanismo;   // mecanismo de asignacion
    int       minimo_kb;   // tamaño minimo de los archivos
    int       maximo_kb;   // tamaño maximo de los archivos
    long long total_bloques; // bloques completos que caben en el disco
} Config;

// Pide los parametros por la entrada estandar y los valida
// Retorna false e informa el error por stderr si algun valor es invalido
bool config_leer(Config *cfg);

// Entrega el nombre de un mecanismo
const char *mecanismo_nombre(Mecanismo m);

// Muestra la configuracion utilizada
void config_mostrar(const Config *cfg);

#endif
