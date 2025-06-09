typedef struct {
    int pid;
    char* path;                // path al archivo de instrucciones
    int tamanio;               // tamaño del proceso en bytes
    int paginas_asignadas;     // cuántas páginas se le asignaron
    t_list* paginas_ocupadas;  // índices de marcos ocupados
    // futuras métricas:
    int instrucciones_solicitadas;
} Proceso;

void* atender_cpu(void* args); 
char* obtener_instruccion_mock(int pid, int pc);
void* atender_kernel(void* args);
void* aceptar_conexiones_wrapper(void* args);
void aceptar_conexiones(int server_fd, char* version);
bool hay_espacio_en_memoria(long tamanio);
void liberar_memoria(int pid);
bool hay_espacio_para(int paginas_necesarias,int cant_paginas);
void destruir_proceso(Proceso* proceso);
void guardar_proceso(int pid, char* path_archivo, int tamanio, int paginas_necesarias);
