#include "asignacion.h"

uint64_t calcular_bloques(int tamano_kb, uint64_t bytes_utiles) {
    uint64_t bytes_archivo = (uint64_t)tamano_kb * 1024;
    uint64_t necesarios = bytes_archivo / bytes_utiles;

    // si el tamaño deja un resto, se necesita un bloque mas
    if (bytes_archivo % bytes_utiles != 0) {
        necesarios++;
    }
    return necesarios;
}
