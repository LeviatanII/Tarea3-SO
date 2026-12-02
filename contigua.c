#include <stdio.h>

#include "asignacion.h"

Resultado contigua_asignar(Disco *disco, Archivo *archivo) {
    uint32_t necesarios = archivo->bloques_datos;
    if (necesarios > disco->bloques_libres) {
        return SIN_ESPACIO;
    }

    // primer ajuste: recorre el disco contando bloques libres consecutivos
    uint32_t consecutivos = 0;
    for (uint32_t i = 0; i < disco->total_bloques; i++) {
        if (disco->tipo[i] != BLOQUE_LIBRE) {
            consecutivos = 0;
            continue;
        }

        consecutivos++;
        if (consecutivos == necesarios) {
            // ocupa el primer tramo libre que tiene el tamaño requerido
            uint32_t inicio = i - (necesarios - 1);
            for (uint32_t b = inicio; b <= i; b++) {
                disco_ocupar(disco, b, BLOQUE_DATOS, archivo->id);
            }
            archivo->primer_bloque = inicio;
            return ASIGNADO;
        }
    }

    // hay bloques libres suficientes, pero estan repartidos en tramos mas cortos
    return SIN_HUECO_CONTIGUO;
}

void contigua_liberar(Disco *disco, const Archivo *archivo) {
    // el tramo completo queda libre y puede unirse con los huecos vecinos
    uint32_t fin = archivo->primer_bloque + archivo->bloques_datos;
    for (uint32_t b = archivo->primer_bloque; b < fin; b++) {
        disco_liberar(disco, b);
    }
}

void contigua_localizar(const Disco *disco, const Archivo *archivo, Acceso *acceso) {
    (void)disco;

    // el bloque se calcula directamente desde el inicio del tramo, sin leer otros
    // bloques: solo se lee el bloque de datos
    acceso->bloque_fisico = archivo->primer_bloque + (uint32_t)acceso->bloque_logico;
    acceso->accesos = 1;

    printf("          recorrido: inicio %u + bloque logico %llu = bloque %u "
           "(calculo directo)\n", (unsigned)archivo->primer_bloque,
           (unsigned long long)acceso->bloque_logico, (unsigned)acceso->bloque_fisico);
}

void contigua_mostrar(const Disco *disco, const Archivo *archivo) {
    (void)disco;

    // la entrada del directorio guarda el inicio y el largo del tramo
    uint32_t inicio = archivo->primer_bloque;
    uint32_t ultimo = inicio + archivo->bloques_datos - 1;
    printf("inicio %u, largo %u ", (unsigned)inicio, (unsigned)archivo->bloques_datos);
    if (inicio == ultimo) {
        printf("(bloque %u)\n", (unsigned)inicio);
    } else {
        printf("(bloques %u..%u)\n", (unsigned)inicio, (unsigned)ultimo);
    }
}
