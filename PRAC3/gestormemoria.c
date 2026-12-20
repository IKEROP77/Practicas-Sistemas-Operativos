

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MEM_TOTAL   2000
#define UNIDAD      100
#define MAX_PROC    256
#define MAX_PART    512
#define ANCHO_UNIDAD 4

#define PEOR_HUECO  1
#define MEJOR_HUECO 2

#define PENDIENTE   0
#define EN_COLA     1
#define EN_MEMORIA  2
#define TERMINADO   3
#define RECHAZADO   4

typedef struct {
    char nombre[32];
    int  llegada;
    int  mem_pedida;
    int  mem;
    int  duracion;
    int  fin;
    int  estado;
} Proceso;

typedef struct {
    int inicio;
    int tam;
    int proc;
} Particion;

static Proceso   procesos[MAX_PROC];
static int       num_procesos = 0;

static Particion memoria[MAX_PART];
static int       num_part = 0;

static int       cola[MAX_PROC];
static int       cola_ini = 0, cola_fin = 0;

static int       algoritmo = PEOR_HUECO;

static int redondear(int mem)
{
