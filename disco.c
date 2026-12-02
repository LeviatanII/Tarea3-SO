#include <stdio.h>
#include <stdlib.h>

#include "disco.h"

bool disco_crear(Disco *disco, const Config *cfg) {
    disco->total_bloques = (uint32_t)cfg->total_bloques;
    disco->bloques_libres = disco->total_bloques;
    disco->bytes_bloque = (uint64_t)cfg->bloque_kb * 1024;
    disco->siguiente = NULL;
    disco->indice = NULL;
    disco->punteros_por_indice = disco->bytes_bloque / BYTES_PUNTERO;

    // calloc deja todos los bloques libres y sin dueño
    disco->tipo = calloc(disco->total_bloques, sizeof *disco->tipo);
    disco->dueno = calloc(disco->total_bloques, sizeof *disco->dueno);

    // solo la enlazada guarda un puntero dentro de cada bloque
    if (cfg->mecanismo == ENLAZADA) {
        disco->siguiente = malloc(disco->total_bloques * sizeof *disco->siguiente);
    }

    // solo la indexada tiene bloques indice; calloc deja todos sin contenido
    if (cfg->mecanismo == INDEXADA) {
        disco->indice = calloc(disco->total_bloques, sizeof *disco->indice);
    }

    if (disco->tipo == NULL || disco->dueno == NULL ||
        (cfg->mecanismo == ENLAZADA && disco->siguiente == NULL) ||
        (cfg->mecanismo == INDEXADA && disco->indice == NULL)) {
        disco_destruir(disco);
        return false;
    }

    if (disco->siguiente != NULL) {
        for (uint32_t i = 0; i < disco->total_bloques; i++) {
            disco->siguiente[i] = SIN_BLOQUE;
        }
    }
    return true;
}

// Libera el contenido de un bloque indice
static void liberar_indice(Disco *disco, uint32_t bloque) {
    if (disco->indice != NULL && disco->indice[bloque] != NULL) {
        free(disco->indice[bloque]->datos);
        free(disco->indice[bloque]);
        disco->indice[bloque] = NULL;
    }
}

void disco_destruir(Disco *disco) {
    // los archivos que siguen en el disco pueden tener bloques indice
    if (disco->indice != NULL && disco->tipo != NULL) {
        for (uint32_t i = 0; i < disco->total_bloques; i++) {
            liberar_indice(disco, i);
        }
    }
    free(disco->indice);
    free(disco->siguiente);
    free(disco->dueno);
    free(disco->tipo);
    disco->indice = NULL;
    disco->siguiente = NULL;
    disco->dueno = NULL;
    disco->tipo = NULL;
}

void disco_ocupar(Disco *disco, uint32_t bloque, TipoBloque tipo, int dueno) {
    disco->tipo[bloque] = (unsigned char)tipo;
    disco->dueno[bloque] = dueno;
    disco->bloques_libres--;
}

void disco_liberar(Disco *disco, uint32_t bloque) {
    disco->tipo[bloque] = BLOQUE_LIBRE;
    disco->dueno[bloque] = 0;
    if (disco->siguiente != NULL) {
        disco->siguiente[bloque] = SIN_BLOQUE;
    }
    liberar_indice(disco, bloque);
    disco->bloques_libres++;
}

uint32_t disco_buscar_libre(const Disco *disco, uint32_t desde) {
    for (uint32_t i = desde; i < disco->total_bloques; i++) {
        if (disco->tipo[i] == BLOQUE_LIBRE) {
            return i;
        }
    }
    return SIN_BLOQUE;
}

void disco_huecos(const Disco *disco, EstadoHuecos *estado) {
    uint32_t actual = 0;

    estado->libres = 0;
    estado->huecos = 0;
    estado->mayor_hueco = 0;

    for (uint32_t i = 0; i < disco->total_bloques; i++) {
        if (disco->tipo[i] != BLOQUE_LIBRE) {
            actual = 0;
            continue;
        }

        // un bloque libre despues de uno ocupado comienza un hueco nuevo
        if (actual == 0) {
            estado->huecos++;
        }
        actual++;
        estado->libres++;
        if (actual > estado->mayor_hueco) {
            estado->mayor_hueco = actual;
        }
    }

    // parte del espacio libre que no sirve para el archivo contiguo mas grande posible
    if (estado->libres == 0) {
        estado->fragmentacion = 0.0;
    } else {
        estado->fragmentacion =
            100.0 * (1.0 - (double)estado->mayor_hueco / (double)estado->libres);
    }
}

char disco_simbolo(int dueno, TipoBloque tipo) {
    if (tipo == BLOQUE_LIBRE) {
        return '.';
    }

    char letra = (char)('A' + (dueno - 1) % 26);
    if (tipo == BLOQUE_INDICE) {
        letra = (char)(letra - 'A' + 'a');
    }
    return letra;
}

void disco_mostrar_mapa(const Disco *disco) {
    if (disco->total_bloques > MAPA_MAX_BLOQUES) {
        return;
    }

    if (disco->indice != NULL) {
        puts("          mapa (. libre, mayuscula = datos, minuscula = bloque indice):");
    } else {
        puts("          mapa (. libre, letra = archivo dueño del bloque):");
    }
    for (uint32_t i = 0; i < disco->total_bloques; i++) {
        if (i % MAPA_ANCHO == 0) {
            printf("%9u ", (unsigned)i);
        }
        putchar(disco_simbolo(disco->dueno[i], (TipoBloque)disco->tipo[i]));
        if (i % MAPA_ANCHO == MAPA_ANCHO - 1 || i == disco->total_bloques - 1) {
            putchar('\n');
        }
    }
}
