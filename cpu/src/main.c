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

int main(int argc, char *argv[]) {

    char* identificador = "cpu1";//= argv[1];
    char* configNombre = "cpu.config";//argv[2];

    loggerCpu = log_create("cpu.log", "CPU", true, LOG_LEVEL_TRACE);
    t_config* configCpu;
    configCpu = iniciar_config(configNombre); //! Lo cambie para mi PC
    inicializar_tlb(configCpu);
    inicializar_cache(configCpu);
    pthread_t thread1, thread2, thread3;

    pthread_create(&thread2, NULL, conectar_cpu_kernel_interrupt, configCpu);
    pthread_create(&thread1, NULL, conectar_cpu_kernel_dispatch, configCpu);
    pthread_create(&thread3, NULL, conectar_cpu_memoria, configCpu);

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);
    pthread_join(thread3, NULL);

    //Libero
        log_destroy(loggerCpu);
        config_destroy(configCpu);
    

}

