#include "main.h"

int main(void) {

    colaNew = getColaNew();
    colaReady = getColaReady();
    sem_init(&semaforoColaNew, 1, 0);
    sem_init(&semaforoColaReady, 1, 0);
    PCB pcb;
    pcb.ME = NULL;
    pcb.MT[0] = 1;
    pcb.MT[1] = 2;
    pcb.PC = 17;
    pcb.PID = 204;
    Proceso proceso;
    PCB pcb1;
    pcb1.ME = NULL;
    pcb1.MT[0] = 1;
    pcb1.MT[1] = 2;
    pcb1.PC = 17;
    pcb1.PID = 205;
    Proceso proceso1;
    PCB pcb2;
    pcb2.ME = NULL;
    pcb2.MT[0] = 1;
    pcb2.MT[1] = 2;
    pcb2.PC = 17;
    pcb2.PID = 206;
    Proceso proceso2;
    colaNewEnqueue(colaNew,pcb,proceso);
    sem_post(&semaforoColaNew);
    colaNewEnqueue(colaNew,pcb1,proceso1);
    sem_post(&semaforoColaNew);
    colaNewEnqueue(colaNew,pcb2,proceso2);
    sem_post(&semaforoColaNew);
    char* protocolo = "FIFO";
    ProcesoReady* arg = malloc(sizeof(ProcesoReady));
    arg->IP = protocolo;
    arg->PUERTO = protocolo;
    arg->tipoDeProtocoloNew = protocolo;
    arg->tipoDeProtocoloReady = protocolo;
    
    pthread_t hilo;
    pthread_create(&hilo, NULL, planificacionLargoPlazoMemoria, arg);

    while(1){
        sem_wait(&semaforoColaReady);
        SubColaReady* sub = colaReadyDequeue(colaReady);
        PCB pcbPrint = sub->datoPCB;
        printf("%d", pcbPrint.PID); fflush(stdout);
    }
    
}

/*int main(void) {

    logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG); //!es para que el paquete no se rompa

    t_log* loggerKernel;
    loggerKernel = iniciar_logger("kernel.log", "KL_LOG");
        t_config* configKernel;
    configKernel = iniciar_config("kernel.config"); //! Le cambie la direccion para mi maquina
	
    //Hilo para que kernel sea cliente de memoria
        pthread_t threadMemoria;
        pthread_create(&threadMemoria, NULL, conectar_kernel_memoria, configKernel);
    
	void iterator(char* value);

    //Creo el hilo de conexion con IO
        char* puertoIO = config_get_string_value(configKernel,"PUERTO_ESCUCHA_IO");
        hilo_servidor* kernelIO = inicializar_hilo_servidor(puertoIO, loggerKernel);
        pthread_t threadIO;
        pthread_create(&threadIO, NULL, funcion_servidor, kernelIO);

    //Creo el hilo de conexion con CPU DISPATCH
        char* puertoCPUDispatch = config_get_string_value(configKernel,"PUERTO_ESCUCHA_DISPATCH");
        hilo_servidor* kernelCPUDispatch = inicializar_hilo_servidor(puertoCPUDispatch, loggerKernel);
        pthread_t threadCPUDispatch;
        pthread_create(&threadCPUDispatch, NULL, funcion_servidor, kernelCPUDispatch);

    //Creo el hilo de conexion con CPU INTERRUPT
        char* puertoCPUInterrupt = config_get_string_value(configKernel,"PUERTO_ESCUCHA_INTERRUPT");
        hilo_servidor* kernelCPUInterrupt = inicializar_hilo_servidor(puertoCPUInterrupt, loggerKernel);
        pthread_t threadCPUInterrupt;
        pthread_create(&threadCPUInterrupt, NULL, funcion_servidor, kernelCPUInterrupt);

    //Espero a que terminen los hilos
        pthread_join(threadIO, NULL);
        pthread_join(threadCPUDispatch, NULL);
        pthread_join(threadCPUInterrupt, NULL);

}*/

