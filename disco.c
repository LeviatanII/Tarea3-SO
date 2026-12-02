#include <stdlib.h>

#include "disco.h"

bool disco_crear(Disco *disco, const Config *cfg) {
    disco->total_bloques = (size_t)cfg->total_bloques;
    disco->bloques_libres = (size_t)cfg->total_bloques;
    disco->bytes_bloque = (uint64_t)cfg->bloque_kb * 1024;
    disco->siguientes = NULL;

    // calloc inicializa todos los bloques como libres
    disco->ocupados = calloc(disco->total_bloques, sizeof *disco->ocupados);
    if (cfg->mecanismo == ENLAZADA) {
        disco->siguientes = calloc(disco->total_bloques, sizeof *disco->siguientes);
    }

    if (disco->ocupados == NULL ||
        (cfg->mecanismo == ENLAZADA && disco->siguientes == NULL)) {
        disco_destruir(disco);
        return false;
    }
    return true;
}

void disco_destruir(Disco *disco) {
    free(disco->siguientes);
    free(disco->ocupados);
    disco->siguientes = NULL;
    disco->ocupados = NULL;
}
