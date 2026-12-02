#ifndef SIMULACION_H
#define SIMULACION_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#include "asignacion.h"
#include "config.h"
#include "disco.h"

// Duracion real, en milisegundos, de un segundo de la simulacion. Se puede reducir
// al compilar (por ejemplo con -DMS_POR_SEGUNDO=20) para hacer pruebas rapidas.
#ifndef MS_POR_SEGUNDO
#define MS_POR_SEGUNDO 1000
#endif

// Tiempos del enunciado, en segundos de la simulacion
#define INTERVALO_CREACION    2
#define INICIO_PERIODICOS     30   // desde aqui se eliminan archivos y se accede a ellos
#define INTERVALO_ELIMINACION 5

// Archivos que se muestran como maximo en la tabla final
#define MAX_TABLA 40

typedef enum {
    FIN_NINGUNO,        // la simulacion sigue en curso
    FIN_SIN_ESPACIO,    // un archivo nuevo no cabe en los bloques libres
    FIN_FRAGMENTACION,  // contigua: hay bloques libres, pero ningun hueco alcanza
    FIN_INTERRUPCION,   // el usuario presiono Ctrl+C
    FIN_ERROR           // fallo la reserva de memoria o la creacion de un hilo
} RazonFin;

typedef struct {
    Config cfg;
    Disco  disco;

    // tabla de archivos que existen en el disco (directorio)
    Archivo *archivos;
    size_t   cantidad;
    size_t   capacidad;
    int      siguiente_id;

    // contadores de la simulacion
    int creados;
    int eliminados;

    // archivo que no se pudo asignar y estado de los huecos en ese momento
    Archivo      rechazado;
    EstadoHuecos huecos_fin;

    // sincronizacion entre los hilos
    pthread_mutex_t mutex;      // protege todo el estado y la salida por pantalla
    pthread_cond_t  cond_fin;   // despierta a los hilos cuando la simulacion termina
    bool            terminada;
    RazonFin        razon;
    int             segundo_fin;
    struct timespec inicio;     // instante de inicio segun CLOCK_MONOTONIC
} Simulacion;

// Crea el disco, la tabla de archivos y las primitivas de sincronizacion.
// Retorna false si algun paso falla, despues de liberar lo que alcanzo a crear.
bool simulacion_iniciar(Simulacion *s, const Config *cfg);

// Crea los hilos de la simulacion y espera a que terminen.
// Retorna false si la simulacion termino por un error.
bool simulacion_ejecutar(Simulacion *s);

// Muestra el motivo de termino y el resumen de la simulacion
void simulacion_mostrar_resumen(const Simulacion *s);

// Destruye las primitivas de sincronizacion y libera la memoria
void simulacion_destruir(Simulacion *s);

#endif
