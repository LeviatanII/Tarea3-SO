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

    Disco disco;
    if (!disco_crear(&disco, &cfg)) {
        fputs("no se pudo reservar memoria para el disco\n", stderr);
        return RET_ERROR;
    }

    // usa el tamaño maximo para repetir la prueba con los mismos datos
    Archivo archivo = {.id = 1, .tamano_kb = cfg.maximo_kb};
    Resultado r = asignar_archivo(cfg.mecanismo, &disco, &archivo);

    if (r == ASIGNADO) {
        printf("archivo de prueba: %d KB en %u bloques de datos y %u bloques indice\n",
               archivo.tamano_kb, (unsigned)archivo.bloques_datos,
               (unsigned)archivo.bloques_indice);
        fputs("bloques: ", stdout);
        mostrar_bloques(cfg.mecanismo, &disco, &archivo);
    } else if (r == SIN_MEMORIA) {
        fputs("no se pudo reservar memoria para los bloques indice\n", stderr);
    } else if (r == SIN_HUECO_CONTIGUO) {
        puts("no hay un tramo contiguo suficiente para el archivo de prueba");
    } else {
        puts("no hay suficientes bloques libres para el archivo de prueba");
    }

    EstadoHuecos huecos;
    disco_huecos(&disco, &huecos);
    printf("bloques libres: %u | huecos: %u | mayor hueco: %u bloques\n",
           (unsigned)huecos.libres, (unsigned)huecos.huecos, (unsigned)huecos.mayor_hueco);
    disco_mostrar_mapa(&disco);

    disco_destruir(&disco);
    return RET_OK;
}
