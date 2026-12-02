#include <stdio.h>

#include "asignacion.h"

uint64_t calcular_bloques(uint64_t bytes_archivo, uint64_t bytes_utiles) {
    uint64_t necesarios = bytes_archivo / bytes_utiles;

    // si el tamaño deja un resto, se necesita un bloque mas
    if (bytes_archivo % bytes_utiles != 0) {
        necesarios++;
    }
    return necesarios;
}

uint64_t bytes_utiles_bloque(Mecanismo m, uint64_t bytes_bloque) {
    // en la enlazada cada bloque reserva espacio para el puntero al siguiente
    if (m == ENLAZADA) {
        return bytes_bloque - BYTES_PUNTERO;
    }
    return bytes_bloque;
}

uint64_t bloques_necesarios(Mecanismo m, uint64_t bytes_archivo, uint64_t bytes_bloque) {
    return calcular_bloques(bytes_archivo, bytes_utiles_bloque(m, bytes_bloque));
}

Resultado asignar_archivo(Mecanismo m, Disco *disco, Archivo *archivo) {
    uint64_t bytes_archivo = (uint64_t)archivo->tamano_kb * 1024;

    archivo->bloques_datos = (uint32_t)bloques_necesarios(m, bytes_archivo,
                                                          disco->bytes_bloque);
    archivo->bloques_indice = 0;
    archivo->primer_bloque = SIN_BLOQUE;

    switch (m) {
    case CONTIGUA: return contigua_asignar(disco, archivo);
    case ENLAZADA: return enlazada_asignar(disco, archivo);
    case INDEXADA: break;
    }
    return SIN_ESPACIO;
}

void mostrar_bloques(Mecanismo m, const Disco *disco, const Archivo *archivo) {
    switch (m) {
    case CONTIGUA: contigua_mostrar(disco, archivo); break;
    case ENLAZADA: enlazada_mostrar(disco, archivo); break;
    case INDEXADA: break;
    }
}

void secuencia_iniciar(Secuencia *s, const char *separador) {
    s->abierta = false;
    s->separador = separador;
}

// Imprime el grupo actual como un bloque suelto o como inicio..fin
static void imprimir_grupo(const Secuencia *s) {
    if (s->inicio == s->anterior) {
        printf("%u", (unsigned)s->inicio);
    } else {
        printf("%u..%u", (unsigned)s->inicio, (unsigned)s->anterior);
    }
}

void secuencia_agregar(Secuencia *s, uint32_t bloque) {
    if (s->abierta && bloque == s->anterior + 1) {
        s->anterior = bloque;
        return;
    }

    // el bloque no continua el grupo, asi que se imprime el grupo anterior
    if (s->abierta) {
        imprimir_grupo(s);
        fputs(s->separador, stdout);
    }
    s->inicio = bloque;
    s->anterior = bloque;
    s->abierta = true;
}

void secuencia_terminar(Secuencia *s) {
    if (s->abierta) {
        imprimir_grupo(s);
    }
    s->abierta = false;
}
