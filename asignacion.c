#include "asignacion.h"

uint64_t calcular_bloques(uint64_t bytes_archivo, uint64_t bytes_utiles) {
    uint64_t necesarios = bytes_archivo / bytes_utiles;

    // si el tamaño deja un resto, se necesita un bloque mas
    if (bytes_archivo % bytes_utiles != 0) {
        necesarios++;
    }
    return necesarios;
}

uint64_t bloques_necesarios(Mecanismo m, uint64_t bytes_archivo, uint64_t bytes_bloque) {
    // en la enlazada cada bloque reserva espacio para el puntero al siguiente
    uint64_t bytes_utiles = m == ENLAZADA ? bytes_bloque - BYTES_PUNTERO : bytes_bloque;
    return calcular_bloques(bytes_archivo, bytes_utiles);
}
