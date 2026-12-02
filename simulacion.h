#ifndef SIMULACION_H
#define SIMULACION_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>

#include "asignacion.h"
#include "config.h"
#include "disco.h"

// Tiempos del enunciado, en segundos de la simulacion
#define INTERVALO_CREACION    2
#define INICIO_PERIODICOS     30
#define INTERVALO_ELIMINACION 5
#define INTERVALO_ACCESO      5

// Archivos que se muestran como maximo en la tabla final
#define MAX_TABLA 40

typedef enum {
    FIN_NINGUNO,
    FIN_SIN_ESPACIO,
    FIN_FRAGMENTACION,
    FIN_INTERRUPCION,
    FIN_ERROR
} RazonFin;

typedef struct {
    Config cfg;
    Disco disco;

    // Tabla de archivos que existen en el disco
    Archivo *archivos;
    size_t cantidad;
    size_t capacidad;
    int siguiente_id;

    // Contadores de la simulacion
    int creados;
    int eliminados;

    // Accesos a posiciones logicas
    int accesos_simulados;
    uint64_t suma_accesos;
    uint32_t max_accesos;

    // Archivo que no se pudo asignar y estado de los huecos
    Archivo rechazado;
    EstadoHuecos huecos_fin;

    // Archivo CSV para registrar la fragmentacion externa
    FILE *csv_fragmentacion;

    // Sincronizacion entre los hilos
    pthread_mutex_t mutex;
    pthread_cond_t cond_fin;
    bool terminada;
    RazonFin razon;
    int segundo_fin;
    struct timespec inicio;

} Simulacion;

// Crea el disco, la tabla y las primitivas de sincronizacion
bool simulacion_iniciar(Simulacion *s, const Config *cfg);

// Ejecuta la simulacion utilizando hilos
bool simulacion_ejecutar(Simulacion *s);

// Muestra el motivo de termino y el resumen
void simulacion_mostrar_resumen(const Simulacion *s);

// Destruye las primitivas y libera la memoria
void simulacion_destruir(Simulacion *s);

#endif