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

uint64_t datos_por_indice(uint64_t bytes_bloque) {
    return bytes_bloque / BYTES_PUNTERO - 1;
}

void calcular_necesidad(Mecanismo m, uint64_t bytes_archivo, uint64_t bytes_bloque,
                        uint64_t *datos, uint64_t *indice) {
    *datos = calcular_bloques(bytes_archivo, bytes_utiles_bloque(m, bytes_bloque));
    *indice = 0;

    // cada bloque indice apunta a lo mas a datos_por_indice bloques de datos
    if (m == INDEXADA) {
        *indice = calcular_bloques(*datos, datos_por_indice(bytes_bloque));
    }
}

uint64_t bloques_necesarios(Mecanismo m, uint64_t bytes_archivo, uint64_t bytes_bloque) {
    uint64_t datos;
    uint64_t indice;

    calcular_necesidad(m, bytes_archivo, bytes_bloque, &datos, &indice);
    return datos + indice;
}

Resultado asignar_archivo(Mecanismo m, Disco *disco, Archivo *archivo) {
    uint64_t bytes_archivo = (uint64_t)archivo->tamano_kb * 1024;
    uint64_t datos;
    uint64_t indice;

    // la configuracion garantiza que el archivo cabe en el disco vacio, por lo que
    // ambas cantidades caben en 32 bits
    calcular_necesidad(m, bytes_archivo, disco->bytes_bloque, &datos, &indice);
    archivo->bloques_datos = (uint32_t)datos;
    archivo->bloques_indice = (uint32_t)indice;
    archivo->primer_bloque = SIN_BLOQUE;

    switch (m) {
    case CONTIGUA: return contigua_asignar(disco, archivo);
    case ENLAZADA: return enlazada_asignar(disco, archivo);
    case INDEXADA: return indexada_asignar(disco, archivo);
    }
    return SIN_ESPACIO;
}

void liberar_archivo(Mecanismo m, Disco *disco, const Archivo *archivo) {
    switch (m) {
    case CONTIGUA: contigua_liberar(disco, archivo); break;
    case ENLAZADA: enlazada_liberar(disco, archivo); break;
    case INDEXADA: indexada_liberar(disco, archivo); break;
    }
}

void localizar_posicion(Mecanismo m, const Disco *disco, const Archivo *archivo,
                        uint64_t posicion, Acceso *acceso) {
    // la posicion se divide por el espacio de datos de cada bloque
    uint64_t bytes_utiles = bytes_utiles_bloque(m, disco->bytes_bloque);

    acceso->posicion = posicion;
    acceso->bloque_logico = posicion / bytes_utiles;
    acceso->desplazamiento = posicion % bytes_utiles;
    acceso->bloque_fisico = SIN_BLOQUE;
    acceso->accesos = 0;

    printf("          bloque logico %llu, desplazamiento %llu (%llu bytes de datos por "
           "bloque)\n", (unsigned long long)acceso->bloque_logico,
           (unsigned long long)acceso->desplazamiento, (unsigned long long)bytes_utiles);

    switch (m) {
    case CONTIGUA: contigua_localizar(disco, archivo, acceso); break;
    case ENLAZADA: enlazada_localizar(disco, archivo, acceso); break;
    case INDEXADA: indexada_localizar(disco, archivo, acceso); break;
    }

    // los datos de cada bloque comienzan al inicio del bloque; en la enlazada
    // el puntero queda en los ultimos bytes
    acceso->direccion_fisica = (uint64_t)acceso->bloque_fisico * disco->bytes_bloque +
                               acceso->desplazamiento;
}

void mostrar_bloques(Mecanismo m, const Disco *disco, const Archivo *archivo) {
    switch (m) {
    case CONTIGUA: contigua_mostrar(disco, archivo); break;
    case ENLAZADA: enlazada_mostrar(disco, archivo); break;
    case INDEXADA: indexada_mostrar(disco, archivo); break;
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
