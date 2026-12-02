#include <stdio.h>

#include "asignacion.h"

int asignar_enlazado(Disco *disco, Archivo *archivo) {
    // cada bloque reserva BYTES_PUNTERO bytes para guardar el indice del siguiente
    uint64_t bytes_utiles = disco->bytes_bloque - BYTES_PUNTERO;
    uint64_t necesarios = calcular_bloques((uint64_t)archivo->tamano_kb * 1024, bytes_utiles);
    if (necesarios > disco->bloques_libres) {
        return 0;
    }

    size_t anterior = 0;
    size_t asignados = 0;
    for (size_t i = 0; i < disco->total_bloques && asignados < necesarios; i++) {
        if (disco->ocupados[i]) {
            continue;
        }

        disco->ocupados[i] = 1;
        disco->siguientes[i] = UINT64_MAX;

        if (asignados == 0) {
            archivo->bloque_inicial = i;
        } else {
            // conecta el bloque anterior con el bloque libre que encontramos
            disco->siguientes[anterior] = i;
        }

        anterior = i;
        asignados++;
    }

    archivo->cantidad_bloques = asignados;
    disco->bloques_libres -= asignados;
    return 1;
}

void mostrar_cadena(const Disco *disco, const Archivo *archivo) {
    uint64_t actual = archivo->bloque_inicial;

    printf("cadena de bloques: ");
    while (actual != UINT64_MAX) {
        printf("%zu -> ", (size_t)actual);
        actual = disco->siguientes[actual];
    }
    puts("fin");
}
