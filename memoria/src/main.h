
#ifndef MAINH
#define MAINH

#include <utils/hello.h>
#define ver "v1.0"
#define PEDIR_INSTRUCCION 1
#define READ 2
#define WRITE 3
#define TRADUCIR_PAGINA 50

extern t_dictionary* tablaProcesos;
extern bool* paginas_ocupadas;
extern char* memoria;
extern int tam_memoria;
extern int tam_pagina;
extern int cant_paginas;
extern t_log* loggerMemoria;


typedef struct {
    int accesos_tabla_paginas;
    int instrucciones_solicitadas;
    int bajadas_a_swap;
    int subidas_a_memoria;
    int lecturas_memoria;
    int escrituras_memoria;
} Metricas;
typedef struct {
    int pid;
    char* path;
    int tamanio;
    t_list* tabla_1er_nivel; // Lista de tablas de 2do nivel
    Metricas* metricas;
} ProcesoEnMemoria;

typedef struct {
    int entrada_1er_nivel;        // índice en la tabla de primer nivel
    t_list* tabla_2do_nivel;      // Lista de entradas de segundo nivel
} EntradaPrimerNivel;

typedef struct {
    int entrada_2do_nivel;        // índice en la tabla de segundo nivel
    int nro_frame;                // Marco asignado
    bool presente;
} EntradaSegundoNivel;

void* atender_cpu(void* args); 
char* obtener_instruccion_mock(int pid, int pc);
void* atender_kernel(void* args);
void* aceptar_conexiones_wrapper(void* args);
void aceptar_conexiones(int server_fd, char* version);
bool hay_espacio_en_memoria(long tamanio);
void liberar_memoria(int pid);
bool hay_espacio_para(int paginas_necesarias,int cant_paginas);
void destruir_procesoEnMemoria(ProcesoEnMemoria* proceso);
void guardar_proceso(int pid, char* path_archivo, int tamanio, int paginas_necesarias);
int traducir_direccion_logica(int pid, int direccion_logica);
int buscar_frame_en_tablas(int pid, int pagina);

#endif