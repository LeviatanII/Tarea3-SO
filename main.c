#include <stdio.h>
#include <time.h>

#include "config.h"
#include "simulacion.h"

#define RET_OK 0
#define RET_ERROR 1
#define RET_ENTRADA 2

static void uso(const char *programa) {
    fprintf(stderr, "uso: %s [semilla]\n", programa);
    fputs("  semilla: entero entre 0 y 2147483647 para repetir una ejecucion\n", stderr);
    fputs("  los demas parametros se ingresan por la entrada estandar\n", stderr);
}

int main(int argc, char *argv[]) {
    Config cfg;

    if (argc > 2) {
        uso(argv[0]);
        return RET_ENTRADA;
    }

    // sin semilla se usa la hora actual, que se muestra para poder repetir la ejecucion
    cfg.seed = (unsigned int)time(NULL);
    if (argc == 2 && !config_leer_seed(argv[1], &cfg.seed)) {
        uso(argv[0]);
        return RET_ENTRADA;
    }

    if (!config_leer(&cfg)) {
        fputs("\nla entrada termino antes de completar la configuracion\n", stderr);
        return RET_ENTRADA;
    }
    config_mostrar(&cfg);

    Simulacion sim;
    if (!simulacion_iniciar(&sim, &cfg)) {
        fputs("no se pudo reservar la memoria de la simulacion\n", stderr);
        return RET_ERROR;
    }

    bool ok = simulacion_ejecutar(&sim);
    simulacion_mostrar_resumen(&sim);
    simulacion_destruir(&sim);

    return ok ? RET_OK : RET_ERROR;
}
