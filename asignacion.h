#ifndef ASIGNACION_H
#define ASIGNACION_H

#include <stddef.h>
#include <stdint.h>

#include "disco.h"

typedef struct {
    int    tamano_kb;         // tamaño del archivo
    size_t bloque_inicial;    // primer bloque del archivo
    size_t cantidad_bloques;  // bloques que ocupa el archivo
} Archivo;

// Calcula los bloques necesarios para un archivo, redondeando hacia arriba
uint64_t calcular_bloques(int tamano_kb, uint64_t bytes_utiles);

// contigua.c
int asignar_contiguo(Disco *disco, Archivo *archivo);

// enlazada.c
int asignar_enlazado(Disco *disco, Archivo *archivo);
void mostrar_cadena(const Disco *disco, const Archivo *archivo);

#endif
