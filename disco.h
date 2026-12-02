#ifndef DISCO_H
#define DISCO_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"

// Bytes que ocupa un puntero a otro bloque dentro del disco
#define BYTES_PUNTERO 4

// Puntero vacio. En la enlazada marca el fin de la cadena.
#define SIN_BLOQUE UINT32_MAX

// El mapa del disco solo se muestra si el disco tiene a lo mas esta cantidad de bloques
#define MAPA_MAX_BLOQUES 256
#define MAPA_ANCHO 64

typedef enum {
    BLOQUE_LIBRE = 0,
    BLOQUE_DATOS,
    BLOQUE_INDICE
} TipoBloque;

typedef struct {
    uint32_t       total_bloques;   // bloques completos del disco
    uint32_t       bloques_libres;  // bloques sin asignar
    uint64_t       bytes_bloque;    // tamaño de cada bloque en bytes
    unsigned char *tipo;            // TipoBloque de cada bloque
    int           *dueno;           // id del archivo de cada bloque, 0 si esta libre
    uint32_t      *siguiente;       // enlazada: puntero guardado en cada bloque
} Disco;

// Resumen de los tramos de bloques libres del disco
typedef struct {
    uint32_t libres;         // bloques libres
    uint32_t huecos;         // tramos de bloques libres consecutivos
    uint32_t mayor_hueco;    // largo del tramo libre mas grande
    double   fragmentacion;  // porcentaje del espacio libre fuera del mayor hueco
} EstadoHuecos;

// Reserva la memoria del disco con todos los bloques libres.
// Retorna false si no se pudo reservar la memoria.
bool disco_crear(Disco *disco, const Config *cfg);

// Libera la memoria del disco
void disco_destruir(Disco *disco);

// Marca un bloque libre como ocupado por un archivo
void disco_ocupar(Disco *disco, uint32_t bloque, TipoBloque tipo, int dueno);

// Marca un bloque ocupado como libre
void disco_liberar(Disco *disco, uint32_t bloque);

// Busca el primer bloque libre desde la posicion indicada.
// Retorna SIN_BLOQUE si no queda ninguno.
uint32_t disco_buscar_libre(const Disco *disco, uint32_t desde);

// Recorre el disco y resume sus tramos de bloques libres
void disco_huecos(const Disco *disco, EstadoHuecos *estado);

// Letra que representa a un archivo: mayuscula para sus datos y minuscula
// para sus bloques indice
char disco_simbolo(int dueno, TipoBloque tipo);

// Muestra el estado de cada bloque si el disco es pequeño
void disco_mostrar_mapa(const Disco *disco);

#endif
