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

int main(void) {


    loggerCpu = log_create("cpu.log", "CPU", true, LOG_LEVEL_INFO);
    t_config* configCpu;
    configCpu = iniciar_config("cpu.config"); //! Lo cambie para mi PC
    inicializar_tlb(configCpu);
    inicializar_cache(configCpu);
    pthread_t thread;
    
        // Creo el hilo para que el kernel envie el pcb con las instrucciones
       //pthread_create(&thread, NULL, conectar_cpu_kernel_dispatch, configCpu);
      // pthread_join(thread, NULL);

    // Creo el hilo para que el kernel envie las interrupciones
       //pthread_create(&thread, NULL, conectar_cpu_kernel_interrupt, configCpu);
       //pthread_join(thread, NULL);

        //log_info(loggerCpu,"Comienza memoria"); 
        //! ver porque siempre hay que esperar que termine kernel, para usar memoria,
        //! deberian correr en simultaneo

    //Creo el hilo para ser cliente con memoria

        pthread_create(&thread, NULL, conectar_cpu_memoria, configCpu);
        pthread_join(thread, NULL);

    //Libero
        log_destroy(loggerCpu);
        config_destroy(configCpu);
    

}

