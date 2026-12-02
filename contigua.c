#include <string.h>

#include "asignacion.h"

int asignar_contiguo(Disco *disco, Archivo *archivo) {
    uint64_t necesarios = calcular_bloques((uint64_t)archivo->tamano_kb * 1024, disco->bytes_bloque);
    if (necesarios > disco->bloques_libres) {
        return 0;
    }

    size_t consecutivos = 0;
    for (size_t i = 0; i < disco->total_bloques; i++) {
        if (disco->ocupados[i]) {
            consecutivos = 0;
            continue;
        }

        consecutivos++;
        if (consecutivos == necesarios) {
            // marca el primer tramo libre que tiene el tamaño requerido
            size_t inicio = i - (consecutivos - 1);
            memset(disco->ocupados + inicio, 1, consecutivos);

            archivo->bloque_inicial = inicio;
            archivo->cantidad_bloques = consecutivos;
            disco->bloques_libres -= consecutivos;
            return 1;
        }
    }

    return 0;
}
