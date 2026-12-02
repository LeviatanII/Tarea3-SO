#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "simulacion.h"

#define CAPACIDAD_INICIAL 16

// Entrega la terminacion del plural segun la cantidad
static const char *plural(uint32_t n) {
    return n == 1 ? "" : "s";
}


// Tiempo


// Instante absoluto en que comienza el segundo indicado de la simulacion
static struct timespec instante(const Simulacion *s, int segundo) {
    struct timespec t = s->inicio;
    t.tv_sec += segundo;
    return t;
}

// Segundos completos transcurridos desde el inicio de la simulacion
static int segundos_transcurridos(const Simulacion *s) {
    struct timespec ahora;
    clock_gettime(CLOCK_MONOTONIC, &ahora);

    long long ms = (long long)(ahora.tv_sec - s->inicio.tv_sec) * 1000 +
                   (ahora.tv_nsec - s->inicio.tv_nsec) / 1000000L;
    return (int)(ms / 1000);
}

// Marca el fin de la simulacion y despierta a todos los hilos que esperan.
// Se llama con el mutex tomado. Solo cuenta el primer motivo de termino.
static void terminar(Simulacion *s, RazonFin razon, int segundo) {
    if (s->terminada) {
        return;
    }
    s->terminada = true;
    s->razon = razon;
    s->segundo_fin = segundo;
    pthread_cond_broadcast(&s->cond_fin);
}

// Espera hasta el segundo indicado o hasta que termine la simulacion.
// Se llama con el mutex tomado y retorna con el mutex tomado.
// Retorna true si se alcanzo el segundo indicado y la simulacion sigue activa.
static bool esperar_hasta(Simulacion *s, int segundo) {
    struct timespec limite = instante(s, segundo);

    // Se repite para tolerar despertares espurios.
    while (!s->terminada) {
        int rc = pthread_cond_timedwait(
            &s->cond_fin, &s->mutex, &limite
        );

        if (rc == ETIMEDOUT) {
            break;
        }

        if (rc != 0) {
            terminar(s, FIN_ERROR, segundos_transcurridos(s));
            break;
        }
    }

    return !s->terminada;
}



// Tabla de archivos


// Asegura que la tabla tenga espacio para un archivo mas
static bool asegurar_capacidad(Simulacion *s) {
    if (s->cantidad < s->capacidad) {
        return true;
    }

    size_t nueva = s->capacidad * 2;
    Archivo *archivos = realloc(s->archivos, nueva * sizeof *archivos);
    if (archivos == NULL) {
        return false;
    }
    s->archivos = archivos;
    s->capacidad = nueva;
    return true;
}

// Quita de la tabla el archivo de la posicion i. Los archivos siguientes se desplazan
// una posicion, asi la tabla se mantiene ordenada por numero de archivo.
static void quitar_archivo(Simulacion *s, size_t i) {
    memmove(&s->archivos[i], &s->archivos[i + 1],
            (s->cantidad - i - 1) * sizeof *s->archivos);
    s->cantidad--;
}

// Entero aleatorio entre 0 y limite - 1. Combina dos llamadas a rand_r() para
// cubrir archivos de mas de 2 GB.
static uint64_t aleatorio_hasta(unsigned int *seed, uint64_t limite) {
    uint64_t alto = (uint64_t)rand_r(seed);
    uint64_t bajo = (uint64_t)rand_r(seed);
    return ((alto << 31) | bajo) % limite;
}

// Muestra la ocupacion del disco, sus huecos y, si es pequeño, el mapa
static void mostrar_estado_disco(const Simulacion *s) {
    EstadoHuecos h;
    disco_huecos(&s->disco, &h);

    printf("          disco: %u/%u bloques ocupados | libres: %u | huecos: %u | "
           "mayor hueco: %u\n",
           (unsigned)(s->disco.total_bloques - h.libres), (unsigned)s->disco.total_bloques,
           (unsigned)h.libres, (unsigned)h.huecos, (unsigned)h.mayor_hueco);
    disco_mostrar_mapa(&s->disco);
}

// Registra la fragmentacion externa en el archivo CSV
static void registrar_fragmentacion(
    Simulacion *s,
    int segundo,
    const char *evento
) {
    if (s->csv_fragmentacion == NULL) {
        return;
    }

    EstadoHuecos h;
    disco_huecos(&s->disco, &h);

    fprintf(
        s->csv_fragmentacion,
        "%d,%s,%u,%u,%u,%.2f\n",
        segundo,
        evento,
        (unsigned)h.libres,
        (unsigned)h.huecos,
        (unsigned)h.mayor_hueco,
        h.fragmentacion
    );

    fflush(s->csv_fragmentacion);
}


// Eventos. Se ejecutan con el mutex tomado.


static void evento_crear(Simulacion *s, int segundo, unsigned int *seed) {
    Mecanismo m = s->cfg.mecanismo;
    unsigned int rango = (unsigned int)(s->cfg.maximo_kb - s->cfg.minimo_kb) + 1;

    Archivo a = {
        .id = s->siguiente_id++,
        .tamano_kb = s->cfg.minimo_kb + (int)((unsigned int)rand_r(seed) % rango),
    };

    // reserva el lugar en la tabla antes de modificar el disco
    if (!asegurar_capacidad(s)) {
        fputs("no se pudo reservar memoria para la tabla de archivos\n", stderr);
        terminar(s, FIN_ERROR, segundo);
        return;
    }

    Resultado r = asignar_archivo(m, &s->disco, &a);

    printf("[t=%3ds] CREAR archivo %d (%c) de %d KB: %u bloque%s de datos", segundo, a.id,
           disco_simbolo(a.id, BLOQUE_DATOS), a.tamano_kb, (unsigned)a.bloques_datos,
           plural(a.bloques_datos));
    if (m == INDEXADA) {
        printf(" + %u bloque%s indice", (unsigned)a.bloques_indice,
               plural(a.bloques_indice));
    }
    putchar('\n');

    if (r == ASIGNADO) {
        s->archivos[s->cantidad++] = a;
        s->creados++;
        fputs("          bloques: ", stdout);
        mostrar_bloques(m, &s->disco, &a);
        mostrar_estado_disco(s);
        registrar_fragmentacion(s, segundo, "crear");
        return;
    }

    // el archivo no cabe: se registra el motivo y termina la simulacion
    s->rechazado = a;
    disco_huecos(&s->disco, &s->huecos_fin);
    registrar_fragmentacion(s, segundo, "rechazo");
    uint32_t necesarios = a.bloques_datos + a.bloques_indice;

    if (r == SIN_HUECO_CONTIGUO) {
        printf("          no cabe: hay %u bloques libres, pero el mayor hueco contiguo "
               "tiene %u\n", (unsigned)s->huecos_fin.libres,
               (unsigned)s->huecos_fin.mayor_hueco);
        terminar(s, FIN_FRAGMENTACION, segundo);
    } else if (r == SIN_ESPACIO) {
        printf("          no cabe: necesita %u bloques y solo quedan %u libres\n",
               (unsigned)necesarios, (unsigned)s->huecos_fin.libres);
        terminar(s, FIN_SIN_ESPACIO, segundo);
    } else {
        fputs("no se pudo reservar memoria para los bloques indice\n", stderr);
        terminar(s, FIN_ERROR, segundo);
    }
}

static void evento_eliminar(Simulacion *s, int segundo, unsigned int *seed) {
    if (s->cantidad == 0) {
        printf("[t=%3ds] ELIMINAR: no hay archivos en el disco\n", segundo);
        return;
    }

    // elige un archivo al azar entre los que existen en el disco
    size_t i = (size_t)rand_r(seed) % s->cantidad;
    Archivo a = s->archivos[i];
    uint32_t total = a.bloques_datos + a.bloques_indice;

    printf("[t=%3ds] ELIMINAR archivo %d (%c) de %d KB: libera %u bloque%s\n", segundo,
           a.id, disco_simbolo(a.id, BLOQUE_DATOS), a.tamano_kb, (unsigned)total,
           plural(total));

    // muestra los bloques antes de liberarlos, porque liberar borra los punteros
    fputs("          bloques: ", stdout);
    mostrar_bloques(s->cfg.mecanismo, &s->disco, &a);

    liberar_archivo(s->cfg.mecanismo, &s->disco, &a);
    quitar_archivo(s, i);
    s->eliminados++;
    mostrar_estado_disco(s);
    registrar_fragmentacion(s, segundo, "eliminar");
}

static void evento_acceder(Simulacion *s, int segundo, unsigned int *seed) {
    if (s->cantidad == 0) {
        printf("[t=%3ds] ACCESO: no hay archivos en el disco\n", segundo);
        return;
    }

    // elige un archivo al azar y una posicion al azar dentro de el
    const Archivo *a = &s->archivos[(size_t)rand_r(seed) % s->cantidad];
    uint64_t bytes = (uint64_t)a->tamano_kb * 1024;
    uint64_t posicion = aleatorio_hasta(seed, bytes);

    printf("[t=%3ds] ACCESO archivo %d (%c), posicion logica %llu (de 0 a %llu)\n",
           segundo, a->id, disco_simbolo(a->id, BLOQUE_DATOS),
           (unsigned long long)posicion, (unsigned long long)(bytes - 1));

    Acceso acceso;
    localizar_posicion(s->cfg.mecanismo, &s->disco, a, posicion, &acceso);
    printf("          ubicacion fisica: bloque %u, byte %llu del disco\n",
           (unsigned)acceso.bloque_fisico, (unsigned long long)acceso.direccion_fisica);
    printf("          accesos a disco: %u\n", (unsigned)acceso.accesos);

    s->accesos_simulados++;
    s->suma_accesos += acceso.accesos;
    if (acceso.accesos > s->max_accesos) {
        s->max_accesos = acceso.accesos;
    }
}


// Hilos


// Crea un archivo en t = 0 y luego cada INTERVALO_CREACION segundos
static void *hilo_creador(void *arg) {
    Simulacion *s = arg;
    unsigned int seed = s->cfg.seed;

    pthread_mutex_lock(&s->mutex);
    for (int k = 0; esperar_hasta(s, k * INTERVALO_CREACION); k++) {
        evento_crear(s, k * INTERVALO_CREACION, &seed);
        fflush(stdout);
    }
    pthread_mutex_unlock(&s->mutex);
    return NULL;
}

// Desde INICIO_PERIODICOS elimina un archivo cada INTERVALO_ELIMINACION segundos
static void *hilo_eliminador(void *arg) {
    Simulacion *s = arg;
    unsigned int seed = s->cfg.seed + 1;

    pthread_mutex_lock(&s->mutex);
    for (int k = 0; ; k++) {
        int segundo = INICIO_PERIODICOS + k * INTERVALO_ELIMINACION;
        if (!esperar_hasta(s, segundo)) {
            break;
        }
        evento_eliminar(s, segundo, &seed);
        fflush(stdout);
    }
    pthread_mutex_unlock(&s->mutex);
    return NULL;
}

// Desde INICIO_PERIODICOS accede a una posicion logica cada INTERVALO_ACCESO segundos
static void *hilo_accesor(void *arg) {
    Simulacion *s = arg;
    unsigned int seed = s->cfg.seed + 2;

    pthread_mutex_lock(&s->mutex);
    for (int k = 0; ; k++) {
        int segundo = INICIO_PERIODICOS + k * INTERVALO_ACCESO;
        if (!esperar_hasta(s, segundo)) {
            break;
        }
        evento_acceder(s, segundo, &seed);
        fflush(stdout);
    }
    pthread_mutex_unlock(&s->mutex);
    return NULL;
}

// Espera Ctrl+C con sigwait() y termina la simulacion de forma ordenada
static void *hilo_senales(void *arg) {
    Simulacion *s = arg;
    sigset_t senales;
    int senal;

    sigemptyset(&senales);
    sigaddset(&senales, SIGINT);
    if (sigwait(&senales, &senal) != 0) {
        return NULL;
    }

    // desde aqui no se cancela, para no terminar con el mutex tomado
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);

    pthread_mutex_lock(&s->mutex);
    if (!s->terminada) {
        int segundo = segundos_transcurridos(s);
        printf("\n[t=%3ds] Ctrl+C recibido: se termina la simulacion\n", segundo);
        terminar(s, FIN_INTERRUPCION, segundo);
        fflush(stdout);
    }
    pthread_mutex_unlock(&s->mutex);
    return NULL;
}


// Interfaz


bool simulacion_iniciar(Simulacion *s, const Config *cfg) {
    memset(s, 0, sizeof *s);
    s->cfg = *cfg;
    s->siguiente_id = 1;
    s->razon = FIN_NINGUNO;

    if (!disco_crear(&s->disco, cfg)) {
        return false;
    }

    s->archivos = malloc(CAPACIDAD_INICIAL * sizeof *s->archivos);
    if (s->archivos == NULL) {
        disco_destruir(&s->disco);
        return false;
    }
    s->capacidad = CAPACIDAD_INICIAL;

    pthread_condattr_t atributos;

if (pthread_condattr_init(&atributos) != 0) {
    free(s->archivos);
    disco_destruir(&s->disco);
    return false;
}

bool ok = pthread_condattr_setclock(
    &atributos, CLOCK_MONOTONIC
) == 0;

if (ok) {
    ok = pthread_cond_init(&s->cond_fin, &atributos) == 0;
}

pthread_condattr_destroy(&atributos);

if (!ok) {
    free(s->archivos);
    disco_destruir(&s->disco);
    return false;
}

if (pthread_mutex_init(&s->mutex, NULL) != 0) {
    pthread_cond_destroy(&s->cond_fin);
    free(s->archivos);
    disco_destruir(&s->disco);
    return false;
}

return true;
}

bool simulacion_ejecutar(Simulacion *s) {

    // Bloquear SIGINT antes de crear los hilos.
    sigset_t senales;

    sigemptyset(&senales);
    sigaddset(&senales, SIGINT);

    int rc = pthread_sigmask(
        SIG_BLOCK, &senales, NULL
    );

    if (rc != 0) {
        fprintf(stderr,
                "Error al bloquear SIGINT: %s\n",
                strerror(rc));

        return false;
    }

    printf("\nse crea un archivo cada %d s; desde t = %d s se elimina uno cada %d s "
           "y se accede a una posicion cada %d s (Ctrl+C para terminar antes)\n\n",
           INTERVALO_CREACION, INICIO_PERIODICOS, INTERVALO_ELIMINACION,
           INTERVALO_ACCESO);
    fflush(stdout);

    clock_gettime(CLOCK_MONOTONIC, &s->inicio);


    // Crear archivo CSV
s->csv_fragmentacion = fopen("fragmentacion.csv", "w");

if (s->csv_fragmentacion != NULL) {
    fprintf(
        s->csv_fragmentacion,
        "segundo,evento,bloques_libres,cantidad_huecos,"
        "mayor_hueco,fragmentacion_externa\n"
    );

    fflush(s->csv_fragmentacion);
} else {
    fprintf(stderr, "aviso: no se pudo crear fragmentacion.csv\n");
}

    pthread_t senal;
    bool hay_senales = pthread_create(&senal, NULL, hilo_senales, s) == 0;
    if (!hay_senales) {
        fputs("aviso: no se pudo crear el hilo de señales, Ctrl+C no tendra efecto\n",
              stderr);
    }

    void *(*funciones[])(void *) = {hilo_creador, hilo_eliminador, hilo_accesor};
    enum { CANTIDAD_HILOS = sizeof funciones / sizeof funciones[0] };
    pthread_t hilos[CANTIDAD_HILOS];
    int creados = 0;

    for (int i = 0; i < CANTIDAD_HILOS; i++) {
        if (pthread_create(&hilos[i], NULL, funciones[i], s) != 0) {
            fputs("no se pudo crear un hilo de la simulacion\n", stderr);
            pthread_mutex_lock(&s->mutex);
            terminar(s, FIN_ERROR, segundos_transcurridos(s));
            pthread_mutex_unlock(&s->mutex);
            break;
        }
        creados++;
    }

    for (int i = 0; i < creados; i++) {
        pthread_join(hilos[i], NULL);
    }

    // sigwait() es un punto de cancelacion, asi que el hilo de señales termina aunque
    // nadie haya presionado Ctrl+C. SIGINT queda bloqueada hasta el final del programa
    // para que un segundo Ctrl+C no corte el resumen.
    if (hay_senales) {
        pthread_cancel(senal);
        pthread_join(senal, NULL);
    }

    if (s->csv_fragmentacion != NULL) {
        fclose(s->csv_fragmentacion);
        s->csv_fragmentacion = NULL;
    }

    return s->razon != FIN_ERROR;
}

static const char *texto_razon(RazonFin razon) {
    switch (razon) {
    case FIN_SIN_ESPACIO:   return "no hay espacio suficiente para un archivo nuevo";
    case FIN_FRAGMENTACION: return "la fragmentacion externa impide asignar un archivo "
                                   "contiguo";
    case FIN_INTERRUPCION:  return "interrumpida por el usuario (Ctrl+C)";
    case FIN_ERROR:         return "error durante la ejecucion";
    case FIN_NINGUNO:       break;
    }
    return "sin terminar";
}

void simulacion_mostrar_resumen(const Simulacion *s) {
    puts("\nfin de la simulacion");
    printf("motivo: %s\n", texto_razon(s->razon));
    printf("duracion: %d s\n", s->segundo_fin);

    if (s->razon == FIN_SIN_ESPACIO || s->razon == FIN_FRAGMENTACION) {
        const Archivo *a = &s->rechazado;
        printf("archivo rechazado: archivo %d de %d KB, necesitaba %u bloques "
               "(libres: %u, mayor hueco: %u)\n", a->id, a->tamano_kb,
               (unsigned)(a->bloques_datos + a->bloques_indice),
               (unsigned)s->huecos_fin.libres, (unsigned)s->huecos_fin.mayor_hueco);
    }

    printf("archivos creados: %d\n", s->creados);
    printf("archivos eliminados: %d\n", s->eliminados);
    printf("archivos en disco: %zu\n", s->cantidad);
    if (s->accesos_simulados > 0) {
        printf("accesos simulados: %d | promedio de bloques leidos: %.2f | maximo: %u\n",
               s->accesos_simulados, (double)s->suma_accesos / s->accesos_simulados,
               (unsigned)s->max_accesos);
    } else {
        puts("accesos simulados: 0");
    }

    // seguimiento de los bloques de cada archivo que sigue en el disco
    puts("\ntabla de archivos en disco:");
    for (size_t i = 0; i < s->cantidad && i < MAX_TABLA; i++) {
        const Archivo *a = &s->archivos[i];
        printf("  archivo %3d (%c) %6d KB: ", a->id, disco_simbolo(a->id, BLOQUE_DATOS),
               a->tamano_kb);
        mostrar_bloques(s->cfg.mecanismo, &s->disco, a);
    }
    if (s->cantidad > MAX_TABLA) {
        printf("  ... y %zu archivos mas\n", s->cantidad - MAX_TABLA);
    }
    disco_mostrar_mapa(&s->disco);

    EstadoHuecos h;
disco_huecos(&s->disco, &h);

uint32_t ocupados = s->disco.total_bloques - h.libres;

double utilizacion =
    100.0 * ocupados / s->disco.total_bloques;

printf("utilizacion del disco: %.2f%%\n", utilizacion);

if (h.libres > 0) {
    double fragmentacion =
        100.0 * (1.0 - (double)h.mayor_hueco / h.libres);

    printf("fragmentacion externa: %.2f%%\n", fragmentacion);
} else {
    puts("fragmentacion externa: no aplica (sin bloques libres)");
}

}

void simulacion_destruir(Simulacion *s) {
    pthread_mutex_destroy(&s->mutex);
    pthread_cond_destroy(&s->cond_fin);
    free(s->archivos);
    s->archivos = NULL;
    disco_destruir(&s->disco);
    if (s->csv_fragmentacion != NULL) {
        fclose(s->csv_fragmentacion);
        s->csv_fragmentacion = NULL;
    }
}
