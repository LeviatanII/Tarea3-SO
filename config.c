#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

static int leer_entero_positivo(const char *mensaje, int *valor) {
    char linea[128];
    char *fin;

    fputs(mensaje, stdout);
    fflush(stdout);

    if (fgets(linea, sizeof linea, stdin) == NULL) {
        return 0;
    }

    // rechaza una linea que supera el espacio disponible
    if (strchr(linea, '\n') == NULL && !feof(stdin)) {
        return 0;
    }

    errno = 0;
    long numero = strtol(linea, &fin, 10);
    if (fin == linea || errno == ERANGE || numero < 1 || numero > INT_MAX) {
        return 0;
    }

    // comprueba que despues del numero solo queden espacios
    while (isspace((unsigned char)*fin)) {
        fin++;
    }
    if (*fin != '\0') {
        return 0;
    }

    *valor = (int)numero;
    return 1;
}

bool config_leer(Config *cfg) {
    int mecanismo;

    if (!leer_entero_positivo("tamaño del disco (mb): ", &cfg->disco_mb) ||
        !leer_entero_positivo("tamaño de cada bloque (kb): ", &cfg->bloque_kb)) {
        fputs("ingresa tamaños enteros positivos\n", stderr);
        return false;
    }

    // convierte a kb y cuenta solo los bloques completos
    cfg->total_bloques = cfg->disco_mb * 1024LL / cfg->bloque_kb;
    if (cfg->total_bloques == 0) {
        fputs("el disco no alcanza para un bloque completo\n", stderr);
        return false;
    }

    puts("1. contigua\n2. enlazada\n3. indexada");
    if (!leer_entero_positivo("mecanismo: ", &mecanismo) || mecanismo > 3) {
        fputs("elige 1, 2 o 3\n", stderr);
        return false;
    }
    cfg->mecanismo = (Mecanismo)mecanismo;

    if (!leer_entero_positivo("tamaño minimo del archivo (kb): ", &cfg->minimo_kb) ||
        !leer_entero_positivo("tamaño maximo del archivo (kb): ", &cfg->maximo_kb) ||
        cfg->minimo_kb > cfg->maximo_kb) {
        fputs("ingresa un rango positivo con minimo menor o igual al maximo\n", stderr);
        return false;
    }

    return true;
}

const char *mecanismo_nombre(Mecanismo m) {
    switch (m) {
    case CONTIGUA: return "contigua";
    case ENLAZADA: return "enlazada";
    case INDEXADA: return "indexada";
    }
    return "desconocido";
}

void config_mostrar(const Config *cfg) {
    printf("bloques disponibles: %lld\n", cfg->total_bloques);
    printf("mecanismo elegido: %s\n", mecanismo_nombre(cfg->mecanismo));
    printf("rango de archivos: %d a %d kb\n", cfg->minimo_kb, cfg->maximo_kb);
}
