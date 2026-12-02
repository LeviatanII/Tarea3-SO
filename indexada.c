#include <stdio.h>
#include <stdlib.h>

#include "asignacion.h"

// Libera los bloques indice reservados en memoria que no se alcanzaron a usar
static void liberar_reservados(BloqueIndice **reservados, uint32_t cantidad) {
    for (uint32_t j = 0; j < cantidad; j++) {
        if (reservados[j] != NULL) {
            free(reservados[j]->datos);
            free(reservados[j]);
        }
    }
    free(reservados);
}

Resultado indexada_asignar(Disco *disco, Archivo *archivo) {
    uint32_t datos = archivo->bloques_datos;
    uint32_t indices = archivo->bloques_indice;
    if ((uint64_t)datos + indices > disco->bloques_libres) {
        return SIN_ESPACIO;
    }

    // reserva primero la memoria de los bloques indice, para no dejar el disco
    // a medio asignar si falta memoria
    uint64_t por_indice = datos_por_indice(disco->bytes_bloque);
    BloqueIndice **reservados = calloc(indices, sizeof *reservados);
    if (reservados == NULL) {
        return SIN_MEMORIA;
    }

    uint32_t restantes = datos;
    for (uint32_t j = 0; j < indices; j++) {
        uint32_t cantidad = restantes < por_indice ? restantes : (uint32_t)por_indice;
        reservados[j] = malloc(sizeof *reservados[j]);
        if (reservados[j] == NULL) {
            liberar_reservados(reservados, indices);
            return SIN_MEMORIA;
        }
        reservados[j]->datos = malloc(cantidad * sizeof *reservados[j]->datos);
        if (reservados[j]->datos == NULL) {
            liberar_reservados(reservados, indices);
            return SIN_MEMORIA;
        }
        reservados[j]->cantidad = cantidad;
        reservados[j]->siguiente = SIN_BLOQUE;
        restantes -= cantidad;
    }

    // cada bloque indice ocupa el primer bloque libre y sus datos los siguientes libres
    uint32_t anterior = SIN_BLOQUE;
    uint32_t bloque = disco_buscar_libre(disco, 0);
    for (uint32_t j = 0; j < indices; j++) {
        BloqueIndice *bi = reservados[j];
        uint32_t bloque_indice = bloque;

        disco_ocupar(disco, bloque_indice, BLOQUE_INDICE, archivo->id);
        disco->indice[bloque_indice] = bi;

        if (anterior == SIN_BLOQUE) {
            archivo->primer_bloque = bloque_indice;
        } else {
            // la ultima entrada del bloque indice anterior enlaza a este
            disco->indice[anterior]->siguiente = bloque_indice;
        }
        anterior = bloque_indice;

        bloque = disco_buscar_libre(disco, bloque_indice + 1);
        for (uint32_t e = 0; e < bi->cantidad; e++) {
            disco_ocupar(disco, bloque, BLOQUE_DATOS, archivo->id);
            bi->datos[e] = bloque;
            bloque = disco_buscar_libre(disco, bloque + 1);
        }
    }

    // el disco ya es dueño de los bloques indice; solo se libera el arreglo auxiliar
    free(reservados);
    return ASIGNADO;
}

void indexada_liberar(Disco *disco, const Archivo *archivo) {
    uint32_t bloque_indice = archivo->primer_bloque;
    while (bloque_indice != SIN_BLOQUE) {
        const BloqueIndice *bi = disco->indice[bloque_indice];

        // primero libera los bloques de datos a los que apunta este bloque indice
        for (uint32_t e = 0; e < bi->cantidad; e++) {
            disco_liberar(disco, bi->datos[e]);
        }

        // lee el enlace antes de liberar el bloque indice, porque liberar borra
        // su contenido
        uint32_t siguiente = bi->siguiente;
        disco_liberar(disco, bloque_indice);
        bloque_indice = siguiente;
    }
}

void indexada_localizar(const Disco *disco, const Archivo *archivo, Acceso *acceso) {
    // el bloque logico indica en que bloque indice y en que entrada esta el puntero
    uint64_t por_indice = datos_por_indice(disco->bytes_bloque);
    uint64_t numero_indice = acceso->bloque_logico / por_indice;
    uint32_t entrada = (uint32_t)(acceso->bloque_logico % por_indice);

    // se lee el primer bloque indice y, si hace falta, se siguen los enlaces
    fputs("          recorrido: ", stdout);
    uint32_t bloque_indice = archivo->primer_bloque;
    printf("indice %u", (unsigned)bloque_indice);
    acceso->accesos = 1;
    for (uint64_t j = 0; j < numero_indice; j++) {
        bloque_indice = disco->indice[bloque_indice]->siguiente;
        printf(" -> indice %u", (unsigned)bloque_indice);
        acceso->accesos++;
    }

    // con el puntero de la entrada se lee el bloque de datos
    acceso->bloque_fisico = disco->indice[bloque_indice]->datos[entrada];
    acceso->accesos++;
    printf(" [entrada %u] -> datos %u\n", (unsigned)entrada, (unsigned)acceso->bloque_fisico);
}

void indexada_mostrar(const Disco *disco, const Archivo *archivo) {
    // recorre los bloques indice del archivo siguiendo el enlace de la ultima entrada
    uint32_t bloque_indice = archivo->primer_bloque;
    while (bloque_indice != SIN_BLOQUE) {
        const BloqueIndice *bi = disco->indice[bloque_indice];

        printf("indice %u -> datos ", (unsigned)bloque_indice);
        Secuencia s;
        secuencia_iniciar(&s, ", ");
        for (uint32_t e = 0; e < bi->cantidad; e++) {
            secuencia_agregar(&s, bi->datos[e]);
        }
        secuencia_terminar(&s);

        bloque_indice = bi->siguiente;
        if (bloque_indice != SIN_BLOQUE) {
            fputs(" | ", stdout);
        }
    }
    putchar('\n');
}
