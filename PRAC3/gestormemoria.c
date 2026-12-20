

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
    return ((mem + UNIDAD - 1) / UNIDAD) * UNIDAD;
}

static int leer_procesos(const char *fichero)
{
    FILE *f = fopen(fichero, "r");
    char linea[256];
    int i, j;

    if (!f) {
        perror(fichero);
        return -1;
    }
    num_procesos = 0;
    while (fgets(linea, sizeof(linea), f) && num_procesos < MAX_PROC) {
        Proceso p;
        if (sscanf(linea, "%31s %d %d %d", p.nombre, &p.llegada,
                   &p.mem_pedida, &p.duracion) != 4)
            continue;
        p.mem    = redondear(p.mem_pedida);
        p.fin    = -1;
        p.estado = PENDIENTE;
        procesos[num_procesos++] = p;
    }
    fclose(f);

    for (i = 1; i < num_procesos; i++) {
        Proceso aux = procesos[i];
        for (j = i - 1; j >= 0 && procesos[j].llegada > aux.llegada; j--)
            procesos[j + 1] = procesos[j];
        procesos[j + 1] = aux;
    }
    return num_procesos;
}

static void iniciar_memoria(void)
{
    num_part = 1;
    memoria[0].inicio = 0;
    memoria[0].tam    = MEM_TOTAL;
    memoria[0].proc   = -1;
    cola_ini = cola_fin = 0;
}

static int buscar_hueco(int tam)
{
    int i, elegido = -1;

    for (i = 0; i < num_part; i++) {
        if (memoria[i].proc != -1 || memoria[i].tam < tam)
            continue;
        if (elegido == -1)
            elegido = i;
        else if (algoritmo == PEOR_HUECO  && memoria[i].tam > memoria[elegido].tam)
            elegido = i;
        else if (algoritmo == MEJOR_HUECO && memoria[i].tam < memoria[elegido].tam)
            elegido = i;

    }
    return elegido;
}

static void asignar(int pos, int proc)
{
    int tam = procesos[proc].mem;
    int i;

    if (memoria[pos].tam > tam) {
        for (i = num_part; i > pos + 1; i--)
            memoria[i] = memoria[i - 1];
        memoria[pos + 1].inicio = memoria[pos].inicio + tam;
        memoria[pos + 1].tam    = memoria[pos].tam - tam;
        memoria[pos + 1].proc   = -1;
        num_part++;
        memoria[pos].tam = tam;
    }
    memoria[pos].proc = proc;
}

static void liberar(int proc)
{
    int i, k;

    for (i = 0; i < num_part; i++)
        if (memoria[i].proc == proc)
            break;
    if (i == num_part)
        return;
    memoria[i].proc = -1;

    if (i + 1 < num_part && memoria[i + 1].proc == -1) {
        memoria[i].tam += memoria[i + 1].tam;
        for (k = i + 1; k < num_part - 1; k++)
            memoria[k] = memoria[k + 1];
        num_part--;
    }

    if (i > 0 && memoria[i - 1].proc == -1) {
        memoria[i - 1].tam += memoria[i].tam;
        for (k = i; k < num_part - 1; k++)
            memoria[k] = memoria[k + 1];
        num_part--;
    }
}

static void escribir_linea(FILE *f, int t)
{
    int i;
    fprintf(f, "%d", t);
    for (i = 0; i < num_part; i++) {
        if (memoria[i].proc == -1)
            fprintf(f, " [%d hueco %d]", memoria[i].inicio, memoria[i].tam);
        else
            fprintf(f, " [%d %s %d]", memoria[i].inicio,
                    procesos[memoria[i].proc].nombre, memoria[i].tam);
    }
    fprintf(f, "\n");
}

static const int paleta[] = {41, 42, 43, 44, 45, 46, 101, 102, 103, 104, 105, 106};
#define NUM_COLORES (int)(sizeof(paleta) / sizeof(paleta[0]))

static int color_proceso(int proc)
{

    return paleta[proc % NUM_COLORES];
}

static void celda(int bg, const char *texto, int ancho)
{
    char buf[64];
    int len = (int)strlen(texto), izq, der, i;

    if (len > ancho) len = ancho;
    izq = (ancho - len) / 2;
    der = ancho - len - izq;
    printf("\x1b[%dm\x1b[30m", bg);
    for (i = 0; i < izq; i++) putchar(' ');
    snprintf(buf, sizeof(buf), "%.*s", len, texto);
    printf("%s", buf);
    for (i = 0; i < der; i++) putchar(' ');
    printf("\x1b[0m");
}

static void dibujar_terminal(int t)
{
    int i;
    printf("t=%-4d |", t);
    for (i = 0; i < num_part; i++) {
        int ancho = memoria[i].tam / UNIDAD * ANCHO_UNIDAD;
        if (memoria[i].proc == -1)
            celda(100, ancho >= 7 ? "hueco" : "", ancho);
        else
            celda(color_proceso(memoria[i].proc),
                  procesos[memoria[i].proc].nombre, ancho);
        printf("|");
    }
    printf("\n");
}

static void html_cabecera(FILE *h)
{
    fprintf(h,
        "<!DOCTYPE html>\n<html lang=\"es\"><head><meta charset=\"utf-8\">\n"
        "<title>Gestor de memoria - %s</title>\n<style>\n"
        "body{font-family:sans-serif;margin:24px;background:#fafafa}\n"
        "h1{font-size:20px}\n"
        ".row{display:flex;align-items:center;margin:3px 0}\n"
        ".t{width:70px;font-family:monospace;font-size:13px}\n"
        ".bar{display:flex;width:1000px;height:30px;border:1px solid #333}\n"
        ".seg{box-sizing:border-box;border-right:1px solid #333;display:flex;"
        "align-items:center;justify-content:center;font-size:12px;"
        "overflow:hidden;color:#000}\n"
        ".seg:last-child{border-right:none}\n"
        ".hueco{background:#ddd;color:#777}\n"
        ".ruler{margin-left:70px;width:1000px;position:relative;height:18px;"
        "font-size:11px;font-family:monospace}\n"
        ".ruler span{position:absolute}\n"
        "</style></head><body>\n"
        "<h1>Particiones dinamicas &mdash; %s (memoria total %d, unidad %d)</h1>\n",
        algoritmo == PEOR_HUECO ? "peor hueco" : "mejor hueco",
        algoritmo == PEOR_HUECO ? "peor hueco" : "mejor hueco",
        MEM_TOTAL, UNIDAD);

    fprintf(h, "<div class=\"ruler\">");
    {
        int a;
        for (a = 0; a <= MEM_TOTAL; a += 500)
            fprintf(h, "<span style=\"left:%d%%\">%d</span>", a * 100 / MEM_TOTAL
                    - (a == MEM_TOTAL ? 4 : 0), a);
    }
    fprintf(h, "</div>\n");
}

static void html_fila(FILE *h, int t)
{
    int i;
    fprintf(h, "<div class=\"row\"><div class=\"t\">t = %d</div><div class=\"bar\">", t);
    for (i = 0; i < num_part; i++) {
        double pct = memoria[i].tam * 100.0 / MEM_TOTAL;
        if (memoria[i].proc == -1) {
            fprintf(h, "<div class=\"seg hueco\" style=\"width:%.3f%%\" "
                       "title=\"hueco: dir %d, tam %d\">hueco %d</div>",
                    pct, memoria[i].inicio, memoria[i].tam, memoria[i].tam);
        } else {
            int p = memoria[i].proc;
            fprintf(h, "<div class=\"seg\" style=\"width:%.3f%%;"
                       "background:hsl(%d,65%%,70%%)\" "
                       "title=\"%s: dir %d, tam %d\">%s</div>",
                    pct, (p * 47) % 360, procesos[p].nombre,
                    memoria[i].inicio, memoria[i].tam, procesos[p].nombre);
        }
    }
    fprintf(h, "</div></div>\n");
}

static void mostrar_cola(void)
{
    int i;
    printf("        cola de espera: ");
    if (cola_ini == cola_fin) {
        printf("(vacia)");
    } else {
        for (i = cola_ini; i < cola_fin; i++)
            printf("%s(%d) ", procesos[cola[i]].nombre, procesos[cola[i]].mem);
    }
    printf("\n");
}

static void simular(void)
{
    FILE *ft = fopen("particiones.txt", "w");
    FILE *fh = fopen("particiones.html", "w");
    int t = 0, i;

    if (!ft || !fh) {
        perror("no se pueden crear los ficheros de salida");
        if (ft) fclose(ft);
        if (fh) fclose(fh);
        return;
    }

    for (i = 0; i < num_procesos; i++) {
        procesos[i].estado = PENDIENTE;
        procesos[i].fin = -1;
    }
    iniciar_memoria();
    html_cabecera(fh);

    printf("\nAlgoritmo: %s\n", algoritmo == PEOR_HUECO ? "PEOR HUECO" : "MEJOR HUECO");
    printf("Memoria total %d, unidad de asignacion %d\n\n", MEM_TOTAL, UNIDAD);

    for (;;) {
        int siguiente = -1, cambio = 0;

        for (i = 0; i < num_procesos; i++) {
            int cand = -1;
            if (procesos[i].estado == PENDIENTE)  cand = procesos[i].llegada;
            if (procesos[i].estado == EN_MEMORIA) cand = procesos[i].fin;
            if (cand != -1 && (siguiente == -1 || cand < siguiente))
                siguiente = cand;
        }
        if (siguiente == -1)
            break;
        t = siguiente;

        for (i = 0; i < num_procesos; i++)
            if (procesos[i].estado == EN_MEMORIA && procesos[i].fin == t) {
                liberar(i);
                procesos[i].estado = TERMINADO;
                cambio = 1;
            }

        for (i = 0; i < num_procesos; i++)
            if (procesos[i].estado == PENDIENTE && procesos[i].llegada == t) {
                if (procesos[i].mem > MEM_TOTAL) {
                    procesos[i].estado = RECHAZADO;
                    printf("AVISO: %s pide %d y no cabe nunca en %d: rechazado\n",
                           procesos[i].nombre, procesos[i].mem_pedida, MEM_TOTAL);
                } else {
                    procesos[i].estado = EN_COLA;
                    cola[cola_fin++] = i;
                }
            }

        while (cola_ini < cola_fin) {
            int p = cola[cola_ini];
            int pos = buscar_hueco(procesos[p].mem);
            if (pos < 0)
                break;
            asignar(pos, p);
            procesos[p].estado = EN_MEMORIA;
            procesos[p].fin = t + procesos[p].duracion;
            cola_ini++;
            cambio = 1;
        }

        if (cambio) {
            escribir_linea(ft, t);
            dibujar_terminal(t);
            mostrar_cola();
            html_fila(fh, t);
        }
    }

    printf("\n        ");
    for (i = 0; i <= MEM_TOTAL; i += 500)
        printf("%-*d", 5 * ANCHO_UNIDAD, i);
    printf("(direcciones)\n");

    fprintf(fh, "</body></html>\n");
    fclose(ft);
    fclose(fh);
    printf("\nResultado guardado en particiones.txt y particiones.html\n");
}

int main(int argc, char *argv[])
{
    const char *fichero = argc > 1 ? argv[1] : "SO.txt";
    int opcion;

    if (leer_procesos(fichero) <= 0) {
        fprintf(stderr, "No se han podido leer procesos de '%s'\n", fichero);
        return 1;
    }
    printf("Leidos %d procesos de '%s'\n", num_procesos, fichero);

    do {
        printf("\n===== GESTOR DE MEMORIA (particiones dinamicas) =====\n");
        printf(" 1. Peor hueco\n");
        printf(" 2. Mejor hueco\n");
        printf(" 0. Salir\n");
        printf("Opcion: ");
        if (scanf("%d", &opcion) != 1)
            break;
        if (opcion == 1 || opcion == 2) {
            algoritmo = opcion;
            simular();
        } else if (opcion != 0) {
            printf("Opcion no valida\n");
        }
    } while (opcion != 0);

    return 0;
}
