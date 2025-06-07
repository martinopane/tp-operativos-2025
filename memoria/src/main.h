typedef struct {
    int pid;
    int tamanio;
    t_list* paginas_asignadas; // lista de int*
} ProcesoEnMemoria;

void* atender_cpu(void* args); 
char* obtener_instruccion_mock(int pid, int pc);
void* atender_kernel(void* args);
void* aceptar_conexiones_wrapper(void* args);
void aceptar_conexiones(int server_fd, char* version);
bool hay_espacio_en_memoria(long tamanio);
void liberar_memoria(int pid);
bool hay_espacio_para(int paginas_necesarias,int cant_paginas);
