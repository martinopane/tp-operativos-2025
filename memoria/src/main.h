
#ifndef MAINH
#define MAINH

#include <utils/hello.h>
#include <math.h>
#define ver "v1.0"
#define PEDIR_INSTRUCCION 1
#define ESPERAR_PROCESO 4
#define READ 2
#define WRITE 3
#define PEDIR_TAMANIO_PAGINA 5
#define REEMPLAZAR_PAGINA 6
#define PEDIR_PAGINA_COMPLETA 7
#define TRADUCIR_PAGINA 50

extern t_dictionary* tablaProcesos;
extern bool* paginas_ocupadas;
extern char* memoria;
extern int tam_memoria;
extern int tam_pagina;
extern int cant_paginas;
extern int ENTRADAS_POR_TABLA;
extern t_log* loggerMemoria;
extern t_dictionary* offsetSwap;
extern int cantidad_niveles;
extern char* path_base;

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
    int numero_entrada;        // índice en la tabla de primer nivel
    t_list* siguiente_nivel;      // Lista de entradas de segundo nivel
} EntradaNivel;

typedef struct {
    int numero_entrada;        // índice en la tabla de segundo nivel
    int nro_frame;                // Marco asignado
    bool presente;
} EntradaFinal;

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

int buscar_frame_en_tablas(int pid, int pagina);

/**
 
 *  El buffer va a tener la estructura de {cantDePaginas - (nro pagina - valor)}, tambien setea presente en false, ya que la funcion esta hecha para swap
    //TODO necesito confirmar si libero el ProcesoEnMemoria o se reutiliza

    @param aSerializar Proceso a serializar
    @param tamanioBuffer donde se va a guardar el tamanio del buffer para chequeos y escrituras

    @param return buffer con las paginas y valores serializados
*/
void* serializar_para_swap(ProcesoEnMemoria* aSerializar, size_t* tamanioBuffer);

void suspension_de_proceso(ProcesoEnMemoria* proceso);
void suspender_paginas(t_list* nivel, int nivel_actual, int pagina_base, FILE* archivoSwap, int* paginas_guardadas) ;
uint32_t contar_paginas_presentes(ProcesoEnMemoria* proceso);
uint32_t cantidad_de_paginas_presentes(t_list* nivel_actual, int nivel, int niveles_totales);
void* valor_en_frame(int frame); //TODO Deberia dar el valor/pagina en ese frame, y si lo saca de ahi me sirve para swap
void asignar_valor_en_frame(int frame, void* valor); //TODO Deberia asignar el valor en ese frame

/**

 *  Saca de swap los datos, y los mete en las tablas, ademas mete el valor en el frame

    @param proceso Donde se van a actualizar los datos
    @param listaDeFrames Lista con los frames donde se guardal los valores
    
*/
void realizar_dump_memory(int pid);
void des_suspension_de_proceso(ProcesoEnMemoria* proceso);
void desuspender_paginas(ProcesoEnMemoria* proceso, FILE* archivoSwap, int paginas_a_recuperar);
uint32_t calcular_numero_pagina(int entrada_1er_nivel, int entrada_2do_nivel);
uint32_t contar_paginas_presentes(ProcesoEnMemoria* aSerializar);
void liberar_espacio_swap(FILE* archivoSwap, int pid);
void* crear_tabla_nivel(int nivel_actual, int niveles_totales, int* paginas_restantes);
void destruir_nivel(t_list* nivel, int nivel_actual, int niveles_totales);
void debug_estructura_paginas(ProcesoEnMemoria* p);

void recorrer_niveles_para_dump(t_list* nivel_actual, int nivel, FILE* archivo, int* paginas_escritas, int paginas_total);
#endif