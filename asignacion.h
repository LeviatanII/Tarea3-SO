#ifndef ASIGNACION_H
#define ASIGNACION_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"
#include "disco.h"

// Entrada del directorio: lo que el sistema guarda de cada archivo
typedef struct {
    int      id;              // identificador del archivo, desde 1
    int      tamano_kb;       // tamaño del archivo
    uint32_t primer_bloque;   // contigua: inicio del tramo
                              // enlazada: primer bloque de la cadena
                              // indexada: primer bloque indice
    uint32_t bloques_datos;   // bloques con datos del archivo
    uint32_t bloques_indice;  // bloques indice (solo indexada)
} Archivo;

typedef enum {
    ASIGNADO,            // el archivo quedo guardado en el disco
    SIN_ESPACIO,         // no hay suficientes bloques libres
    SIN_HUECO_CONTIGUO,  // hay bloques libres, pero ningun tramo contiguo alcanza
    SIN_MEMORIA          // no se pudo reservar la memoria de los bloques indice
} Resultado;

// Resultado de localizar una posicion logica dentro de un archivo
typedef struct {
    uint64_t posicion;          // byte logico pedido, desde 0
    uint64_t bloque_logico;     // bloque del archivo que contiene la posicion
    uint64_t desplazamiento;    // byte dentro de ese bloque
    uint32_t bloque_fisico;     // bloque del disco que contiene la posicion
    uint64_t direccion_fisica;  // byte del disco que corresponde a la posicion
    uint32_t accesos;           // bloques que se leen del disco para encontrarlo
} Acceso;

// Calcula los bloques de bytes_utiles necesarios para guardar bytes_archivo,
// redondeando hacia arriba
uint64_t calcular_bloques(uint64_t bytes_archivo, uint64_t bytes_utiles);

// Bytes de cada bloque que quedan para datos segun el mecanismo
uint64_t bytes_utiles_bloque(Mecanismo m, uint64_t bytes_bloque);

// Punteros a datos que guarda cada bloque indice: todos menos el enlace
uint64_t datos_por_indice(uint64_t bytes_bloque);

// Calcula los bloques de datos y los bloques indice que necesita un archivo
void calcular_necesidad(Mecanismo m, uint64_t bytes_archivo, uint64_t bytes_bloque,
                        uint64_t *datos, uint64_t *indice);

// Calcula el total de bloques que ocupa un archivo segun el mecanismo
uint64_t bloques_necesarios(Mecanismo m, uint64_t bytes_archivo, uint64_t bytes_bloque);

// Calcula los bloques del archivo y lo guarda en el disco con el mecanismo elegido
Resultado asignar_archivo(Mecanismo m, Disco *disco, Archivo *archivo);

// Libera todos los bloques de un archivo con el mecanismo elegido
void liberar_archivo(Mecanismo m, Disco *disco, const Archivo *archivo);

// Localiza en el disco una posicion logica del archivo, muestra el recorrido
// y cuenta los bloques que se leen para encontrarla
void localizar_posicion(Mecanismo m, const Disco *disco, const Archivo *archivo,
                        uint64_t posicion, Acceso *acceso);

// Muestra los bloques que ocupa un archivo
void mostrar_bloques(Mecanismo m, const Disco *disco, const Archivo *archivo);

// Imprime una lista de bloques agrupando los consecutivos como inicio..fin
typedef struct {
    uint32_t    inicio;      // primer bloque del grupo actual
    uint32_t    anterior;    // ultimo bloque agregado
    bool        abierta;     // indica si hay un grupo sin imprimir
    const char *separador;   // texto entre dos grupos
} Secuencia;

void secuencia_iniciar(Secuencia *s, const char *separador);
void secuencia_agregar(Secuencia *s, uint32_t bloque);
void secuencia_terminar(Secuencia *s);

// contigua.c
Resultado contigua_asignar(Disco *disco, Archivo *archivo);
void contigua_liberar(Disco *disco, const Archivo *archivo);
void contigua_localizar(const Disco *disco, const Archivo *archivo, Acceso *acceso);
void contigua_mostrar(const Disco *disco, const Archivo *archivo);

// enlazada.c
Resultado enlazada_asignar(Disco *disco, Archivo *archivo);
void enlazada_liberar(Disco *disco, const Archivo *archivo);
void enlazada_localizar(const Disco *disco, const Archivo *archivo, Acceso *acceso);
void enlazada_mostrar(const Disco *disco, const Archivo *archivo);

// indexada.c
Resultado indexada_asignar(Disco *disco, Archivo *archivo);
void indexada_liberar(Disco *disco, const Archivo *archivo);
void indexada_localizar(const Disco *disco, const Archivo *archivo, Acceso *acceso);
void indexada_mostrar(const Disco *disco, const Archivo *archivo);

#endif
