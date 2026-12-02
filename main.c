#include <stdint.h>
#include <stdio.h>

#include "asignacion.h"
#include "config.h"
#include "disco.h"

#define RET_OK 0
#define RET_ERROR 1
#define RET_ENTRADA 2

int main(void) {
    Config cfg;

    if (!config_leer(&cfg)) {
        fputs("\nla entrada termino antes de completar la configuracion\n", stderr);
        return RET_ENTRADA;
    }
    config_mostrar(&cfg);

    if (cfg.mecanismo == INDEXADA) {
        return RET_OK;
    }

    Disco disco;
    if (!disco_crear(&disco, &cfg)) {
        fputs("no se pudo reservar memoria para el disco\n", stderr);
        return RET_ERROR;
    }

    // usa el tamaño maximo para repetir la prueba con los mismos datos
    Archivo archivo = {.tamano_kb = cfg.maximo_kb};
    int asignado = cfg.mecanismo == CONTIGUA ? asignar_contiguo(&disco, &archivo)
                                             : asignar_enlazado(&disco, &archivo);

    if (asignado) {
        printf("archivo de prueba: %d kb\n", archivo.tamano_kb);
        if (cfg.mecanismo == CONTIGUA) {
            size_t ultimo = archivo.bloque_inicial + (archivo.cantidad_bloques - 1);
            printf("bloques asignados: %zu (del %zu al %zu)\n",
                   archivo.cantidad_bloques, archivo.bloque_inicial, ultimo);
        } else {
            printf("bloques asignados: %zu\n", archivo.cantidad_bloques);
            mostrar_cadena(&disco, &archivo);
        }
        printf("bloques libres: %zu\n", disco.bloques_libres);
    } else if (cfg.mecanismo == CONTIGUA) {
        puts("no hay suficientes bloques contiguos para el archivo de prueba");
    } else {
        puts("no hay suficientes bloques libres para el archivo de prueba");
    }

    disco_destruir(&disco);
    return RET_OK;
}
