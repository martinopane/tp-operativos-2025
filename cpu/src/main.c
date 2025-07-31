#define ver "v1.0"
#include "main.h"

int conexionMemoria;
int conexionKernelDispatch;
int conexionKernelInterrupt;
t_log* loggerCpu;
t_config* configCpu;

t_list* tlb;
int entradas_tlb;
char* algoritmo_reemplazo;

t_list* cache;
int entradas_cache;
int tam_pagina;

char* algoritmo_cache;
int retardo_cache;
int puntero_cache;
int contador_traducciones;
int main(int argc, char *argv[]) {

    char* identificador = argv[1];
    char* configNombre = argv[2];
    contador_traducciones = 0;
    char *nombreLog= string_from_format("%s.log",argv[1]); //para que sea un .log
    loggerCpu = log_create(nombreLog, argv[1] ,1,LOG_LEVEL_TRACE);
    t_config* configCpu;
    configCpu = iniciar_config(configNombre); //! Lo cambie para mi PC
    inicializar_tlb(configCpu);
    inicializar_cache(configCpu);
    pthread_t thread1, thread2, thread3;

    t_config* configConexiones = iniciar_config("CPU.config");
    pthread_create(&thread2, NULL, conectar_cpu_kernel_interrupt, configConexiones);
    pthread_create(&thread1, NULL, conectar_cpu_kernel_dispatch, configConexiones);
    pthread_create(&thread3, NULL, conectar_cpu_memoria, configConexiones);

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);
    pthread_join(thread3, NULL);

    //Libero
        log_destroy(loggerCpu);
        config_destroy(configCpu);
    

}

