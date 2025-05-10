#include "main.h"

int main(char *pseudocodigo,long tamanioPseudocodigo){

    //**inicializar TODAS las cosas
    colaNew=getColaNew();
    colaReady=getColaReady();
    colaExit=getColaExit();
    sem_init(&semaforoColaNew, 0, 0);
    sem_init(&semaforoColaReady, 0, 0);
    sem_init(&semaforoColaExit, 0, 0);
    sem_init(&semaforoSeLiberoMemoria, 0, 0);

    //TODO obtener parametros del config
    t_config *configKernel = config_create("kernel.config");
    char *IPMemoria=config_get_string_value(configKernel,"IP_MEMORIA");
    char *puertoMemoria=config_get_string_value(configKernel,"PUERTO_MEMORIA");
    t_log_level logLevel=config_get_string_value(configKernel,"LOG_LEVEL");

    //**LEE HASTA QUE SE INGRSE UN ENTER
    char* leido;	
	leido = readline(">");
	while (strcmp(leido,""))
	{	
		leido = readline(">");
	}
    
    //TODO GESTIONAR IO

    //TODO leer Pseudocodigo e insertar en la cola NEW sem_wait(otroschicos)
    
    //TODO hacer largo plazo entrada

    //TODO hacer corto plazo

    //TODO hacer largo plazo EXIT
    LiberarPCB *liberarPCB;
    liberarPCB->IP=IPMemoria;
    liberarPCB->PUERTO=puertoMemoria;
    liberarPCB->logLevel=logLevel;
    
    pthread_t hiloLiberar;
    pthread_create(&hiloLiberar,NULL,planificacionLargoPlazoLiberar,liberarPCB);


    //** agregar join de todos los hilos
    pthread_join(hiloLiberar,NULL);
}




/* int main() {
    t_log* logger = log_create("log.log", "TEST", true, LOG_LEVEL_TRACE);

    PCB pcb;
    pcb.PID = 777;
    pcb.PC = 15;
    for (int i = 0; i < 5; i++) {
        pcb.ME[i] = malloc(sizeof(Estado));
        pcb.ME[i]->tipo = i;
        pcb.ME[i]->cantidadDeVecesQueEntro = i + 1;  // 1, 2, 3, 4
        pcb.MT[i] = (i + 1) * 10;  // 10, 20, 30, 40
    }
    pcb.estadoActual = READY;

    int bytes = 0;
    void* stream = serializar_pcb(&pcb,&bytes);
    PCB pcb1 = *deserializar_pcb(stream);

    mostrarMetricasDeEstado(logger, pcb1);

    // Liberar memoria
    for (int i = 0; i < 4; i++) {
        free(pcb.ME[i]);
    }
    log_destroy(logger);
    return 0;
}*/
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

