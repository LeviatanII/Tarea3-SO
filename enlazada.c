#include <stdio.h>

#include "asignacion.h"

Resultado enlazada_asignar(Disco *disco, Archivo *archivo) {
    uint32_t necesarios = archivo->bloques_datos;
    if (necesarios > disco->bloques_libres) {
        return SIN_ESPACIO;
    }

    // toma los primeros bloques libres, sin importar si son consecutivos
    uint32_t anterior = SIN_BLOQUE;
    uint32_t bloque = disco_buscar_libre(disco, 0);
    for (uint32_t asignados = 0; asignados < necesarios; asignados++) {
        disco_ocupar(disco, bloque, BLOQUE_DATOS, archivo->id);
        disco->siguiente[bloque] = SIN_BLOQUE;

        if (anterior == SIN_BLOQUE) {
            archivo->primer_bloque = bloque;
        } else {
            // el bloque anterior guarda el puntero al bloque que encontramos
            disco->siguiente[anterior] = bloque;
        }

        anterior = bloque;
        bloque = disco_buscar_libre(disco, bloque + 1);
    }

    return ASIGNADO;
}

void enlazada_liberar(Disco *disco, const Archivo *archivo) {
    // lee el puntero de cada bloque antes de liberarlo, porque liberar lo borra
    uint32_t bloque = archivo->primer_bloque;
    while (bloque != SIN_BLOQUE) {
        uint32_t siguiente = disco->siguiente[bloque];
        disco_liberar(disco, bloque);
        bloque = siguiente;
    }
}

void enlazada_localizar(const Disco *disco, const Archivo *archivo, Acceso *acceso) {
    // hay que leer cada bloque de la cadena para conocer el puntero al siguiente,
    // desde el primero hasta el bloque logico pedido
    Secuencia s;
    secuencia_iniciar(&s, " -> ");
    fputs("          recorrido: ", stdout);

    uint32_t bloque = archivo->primer_bloque;
    secuencia_agregar(&s, bloque);
    acceso->accesos = 1;
    for (uint64_t i = 0; i < acceso->bloque_logico; i++) {
        bloque = disco->siguiente[bloque];
        secuencia_agregar(&s, bloque);
        acceso->accesos++;
    }
    secuencia_terminar(&s);
    puts(" (siguiendo los punteros desde el primer bloque)");

    acceso->bloque_fisico = bloque;
}

void enlazada_mostrar(const Disco *disco, const Archivo *archivo) {
    // sigue los punteros desde el primer bloque hasta la marca de fin
    Secuencia s;
    secuencia_iniciar(&s, " -> ");
    fputs("cadena ", stdout);
    for (uint32_t b = archivo->primer_bloque; b != SIN_BLOQUE; b = disco->siguiente[b]) {
        secuencia_agregar(&s, b);
    }
    secuencia_terminar(&s);
    puts(" -> fin");
}
