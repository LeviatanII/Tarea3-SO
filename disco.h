#ifndef DISCO_H
#define DISCO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "config.h"

// Bytes que ocupa un puntero a otro bloque dentro del disco
#define BYTES_PUNTERO 8

typedef struct {
    size_t         total_bloques;   // bloques completos del disco
    size_t         bloques_libres;  // bloques sin asignar
    uint64_t       bytes_bloque;    // tamaño de cada bloque en bytes
    unsigned char *ocupados;        // 1 si el bloque esta ocupado
    uint64_t      *siguientes;      // enlazada: indice del siguiente bloque
} Disco;

// Reserva la memoria del disco con todos los bloques libres.
// Retorna false si no se pudo reservar la memoria.
bool disco_crear(Disco *disco, const Config *cfg);

// Libera la memoria del disco
void disco_destruir(Disco *disco);

#endif
