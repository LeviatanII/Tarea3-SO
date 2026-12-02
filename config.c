#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "asignacion.h"
#include "config.h"

#define LARGO_LINEA 128

typedef enum {
    LECTURA_OK,
    LECTURA_INVALIDA,
    LECTURA_FIN
} Lectura;

// Muestra el mensaje y lee una linea sin los espacios del inicio y del final.
// Una linea mas larga que el buffer se descarta completa y se considera invalida.
static Lectura leer_linea(const char *mensaje, char *linea, size_t largo) {
    fputs(mensaje, stdout);
    fflush(stdout);

    if (fgets(linea, (int)largo, stdin) == NULL) {
        return LECTURA_FIN;
    }

    if (strchr(linea, '\n') == NULL && !feof(stdin)) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {
        }
        return LECTURA_INVALIDA;
    }

    // quita los espacios del final, incluido el salto de linea
    size_t n = strlen(linea);
    while (n > 0 && isspace((unsigned char)linea[n - 1])) {
        linea[--n] = '\0';
    }

    // quita los espacios del inicio
    size_t i = 0;
    while (isspace((unsigned char)linea[i])) {
        i++;
    }
    memmove(linea, linea + i, n - i + 1);
    return LECTURA_OK;
}

// Convierte el texto a un entero entre minimo y maximo, sin caracteres sobrantes
static bool texto_a_entero(const char *texto, long long minimo, long long maximo,
                           int *valor) {
    char *fin;

    errno = 0;
    long long numero = strtoll(texto, &fin, 10);
    if (fin == texto || *fin != '\0' || errno == ERANGE ||
        numero < minimo || numero > maximo) {
        return false;
    }

    *valor = (int)numero;
    return true;
}

// Pide un entero entre minimo y maximo hasta que el valor sea valido.
// Retorna false si la entrada termina.
static bool pedir_entero(const char *mensaje, long long minimo, long long maximo,
                         int *valor) {
    char linea[LARGO_LINEA];

    for (;;) {
        Lectura r = leer_linea(mensaje, linea, sizeof linea);
        if (r == LECTURA_FIN) {
            return false;
        }
        if (r == LECTURA_OK && texto_a_entero(linea, minimo, maximo, valor)) {
            return true;
        }
        printf("  valor invalido: ingresa un entero entre %lld y %lld\n", minimo, maximo);
    }
}

// Pide el mecanismo por su numero o por su nombre, sin importar mayusculas.
// Retorna false si la entrada termina.
static bool pedir_mecanismo(Mecanismo *mecanismo) {
    char linea[LARGO_LINEA];

    for (int m = CONTIGUA; m <= INDEXADA; m++) {
        printf("%d. %s\n", m, mecanismo_nombre((Mecanismo)m));
    }

    for (;;) {
        Lectura r = leer_linea("mecanismo: ", linea, sizeof linea);
        if (r == LECTURA_FIN) {
            return false;
        }

        for (char *c = linea; *c != '\0'; c++) {
            *c = (char)tolower((unsigned char)*c);
        }

        for (int m = CONTIGUA; m <= INDEXADA; m++) {
            char numero[2] = {(char)('0' + m), '\0'};
            if (r == LECTURA_OK && (strcmp(linea, numero) == 0 ||
                                    strcmp(linea, mecanismo_nombre((Mecanismo)m)) == 0)) {
                *mecanismo = (Mecanismo)m;
                return true;
            }
        }
        puts("  valor invalido: ingresa 1, 2, 3, contigua, enlazada o indexada");
    }
}

// Pide un tamaño de archivo que sea al menos minimo_kb y que quepa en el disco vacio.
// Retorna false si la entrada termina.
static bool pedir_tamano_archivo(const char *mensaje, const Config *cfg,
                                 int minimo_kb, int *valor) {
    uint64_t bytes_bloque = (uint64_t)cfg->bloque_kb * 1024;

    for (;;) {
        if (!pedir_entero(mensaje, minimo_kb, INT_MAX, valor)) {
            return false;
        }

        uint64_t necesarios = bloques_necesarios(cfg->mecanismo,
                                                 (uint64_t)*valor * 1024, bytes_bloque);
        if (necesarios <= (uint64_t)cfg->total_bloques) {
            return true;
        }
        printf("  un archivo de %d KB necesita %llu bloques y el disco solo tiene %lld\n",
               *valor, (unsigned long long)necesarios, cfg->total_bloques);
    }
}

bool config_leer(Config *cfg) {
    if (!pedir_entero("tamaño del disco (MB): ", 1, INT_MAX, &cfg->disco_mb)) {
        return false;
    }

    // el bloque debe caber en el disco y el disco no puede superar MAX_BLOQUES
    long long disco_kb = cfg->disco_mb * 1024LL;
    long long minimo_bloque = (disco_kb + MAX_BLOQUES - 1) / MAX_BLOQUES;
    long long maximo_bloque = disco_kb < INT_MAX ? disco_kb : INT_MAX;
    if (minimo_bloque > 1) {
        printf("  con este disco el bloque debe medir al menos %lld KB "
               "para no superar %d bloques\n", minimo_bloque, MAX_BLOQUES);
    }
    if (!pedir_entero("tamaño de cada bloque (KB): ", minimo_bloque, maximo_bloque,
                      &cfg->bloque_kb)) {
        return false;
    }

    // cuenta solo los bloques completos
    cfg->total_bloques = disco_kb / cfg->bloque_kb;

    if (!pedir_mecanismo(&cfg->mecanismo)) {
        return false;
    }

    if (!pedir_tamano_archivo("tamaño minimo de los archivos (KB): ", cfg, 1,
                              &cfg->minimo_kb) ||
        !pedir_tamano_archivo("tamaño maximo de los archivos (KB): ", cfg,
                              cfg->minimo_kb, &cfg->maximo_kb)) {
        return false;
    }

    return true;
}

bool config_leer_seed(const char *texto, unsigned int *seed) {
    int valor;

    if (!texto_a_entero(texto, 0, INT_MAX, &valor)) {
        return false;
    }
    *seed = (unsigned int)valor;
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
    printf("disco: %d MB divididos en %lld bloques de %d KB\n",
           cfg->disco_mb, cfg->total_bloques, cfg->bloque_kb);
    printf("mecanismo: %s\n", mecanismo_nombre(cfg->mecanismo));
    printf("archivos: entre %d y %d KB\n", cfg->minimo_kb, cfg->maximo_kb);
    printf("semilla: %u\n", cfg->seed);
}
