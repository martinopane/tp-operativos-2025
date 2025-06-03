#include "main.h"

int main(char *pseudocodigo,long tamanioPseudocodigo){

    //**inicializar TODAS las cosas
        //Iniciar las colas
            colaNew=getColaNew();
            colaReady=getColaReady();
            colaExit=getColaExit();

        //Iniciar los semaforos
            sem_init(&semaforoColaNew, 0, 0);
            sem_init(&semaforoColaReady, 0, 0);
            sem_init(&semaforoColaExit, 0, 0);
            sem_init(&semaforoSeLiberoMemoria, 0, 0);

        //Iniciar los mutex
            sem_init(&mutexReady, 0, 1);
            sem_init(&mutexNew, 0, 1);
            sem_init(&mutexExit, 0, 1);

    //TODO obtener parametros del config
        t_config *configKernel = config_create("kernel.config");
        char *IPMemoria=config_get_string_value(configKernel,"IP_MEMORIA");
        char *puertoMemoria=config_get_string_value(configKernel,"PUERTO_MEMORIA");
        char *protocoloNew=config_get_string_value(configKernel,"ALGORITMO_INGRESO_A_READY");
        char *protocoloReady=config_get_string_value(configKernel,"ALGORITMO_CORTO_PLAZO");
        char *puertoDispatch=config_get_string_value(configKernel,"PUETO_ESCUCHA_DISPATCH");
        char *puertoInterrupt=config_get_string_value(configKernel,"PUERTO_ESCUCHA_INTERRUPT");
        char* logLevel = config_get_string_value(configKernel,"LOG_LEVEL");

    //**LEE HASTA QUE SE INGRSE UN ENTER
        char* leido;	
        leido = readline(">");
        while (strcmp(leido,""))
        {	
            leido = readline(">");
        }
    
    //** meter el path del psudocogigo en new
        Proceso proceso;
        proceso.path = pseudocodigo;
        proceso.tamanio = tamanioPseudocodigo;
        SubColaNew* subColaNew;
        subColaNew->proceso = proceso;
        colaNewEnqueue(colaNew,subColaNew);
        sem_post(&semaforoColaNew);

    //TODO GESTIONAR IO
    
    //** hacer largo plazo entrada
        ProcesoReady* procesoReady;
        procesoReady->IP = IPMemoria;
        procesoReady->PUERTO = puertoMemoria;
        procesoReady->tipoDeProtocoloNew = protocoloNew;
        procesoReady->tipoDeProtocoloReady = protocoloReady;

        pthread_t hiloLargoPlazo;
        pthread_create(&hiloLargoPlazo,NULL,planificacionLargoPlazoLiberar,procesoReady);

    //** hacer corto plazo
        hilo_servidorCPU* hiloServidorCPU;
        hiloServidorCPU->logLevel = logLevel;
        hiloServidorCPU->protocolo = protocoloReady;
        hiloServidorCPU->PUERTODISPATCH = puertoDispatch;
        hiloServidorCPU->PUERTOINTERRUPT = puertoInterrupt;

        pthread_t hiloCortoPlazo;
        pthread_create(&hiloCortoPlazo,NULL,funcion_servidorCPU,hiloServidorCPU);

    //** hacer largo plazo EXIT
        LiberarPCB *liberarPCB;
        liberarPCB->IP=IPMemoria;
        liberarPCB->PUERTO=puertoMemoria;
        liberarPCB->logLevel=logLevel;
        
        pthread_t hiloLargoPlazoExit;
        pthread_create(&hiloLargoPlazoExit,NULL,planificacionLargoPlazoLiberar,liberarPCB);


    //** agregar join de todos los hilos
        pthread_join(hiloLargoPlazo,NULL);
        pthread_join(hiloLargoPlazoExit,NULL);
        pthread_join(hiloCortoPlazo,NULL);

    return 0;
}


/*int main(){
    t_log* logger = log_create("log.log", "TEST", true, LOG_LEVEL_TRACE);
    ProcesoReady* procesoReady = malloc(sizeof(ProcesoReady));
    procesoReady->IP = "111";
    procesoReady->PUERTO = "111";
    procesoReady->tipoDeProtocoloNew = "FIFO";
    procesoReady->tipoDeProtocoloReady = "FIFO";

    PCB pcbGenerico;
    Proceso procesoGenerico;
    colaNew=getColaNew();
    colaReady=getColaReady();
    colaExit=getColaExit();
    sem_init(&semaforoColaNew, 0, 0);
    sem_init(&semaforoColaReady, 0, 0);
    sem_init(&semaforoColaExit, 0, 0);
    sem_init(&mutexReady, 0, 1);
    sem_init(&mutexNew, 0, 1);
    sem_init(&mutexExit, 0, 1);

    colaNewEnqueue(colaNew,pcbGenerico,procesoGenerico);
    sem_post(&semaforoColaNew);
    colaNewEnqueue(colaNew,pcbGenerico,procesoGenerico);
    sem_post(&semaforoColaNew);
    colaNewEnqueue(colaNew,pcbGenerico,procesoGenerico);
    sem_post(&semaforoColaNew);

    pthread_t hiloLargoPlazo;
    pthread_create(&hiloLargoPlazo,NULL,planificacionLargoPlazoMemoria,procesoReady);

    LiberarPCB* arg = malloc(sizeof(LiberarPCB));
    arg->IP = "hola";
    arg->PUERTO = "mundo";
    arg->logLevel = 0;

    pthread_t hiloLargoPlazoExit;
    pthread_create(&hiloLargoPlazoExit,NULL,planificacionLargoPlazoLiberar,arg);

    while(1){
        sem_wait(&semaforoColaReady);
        sem_wait(&mutexReady);
        PCB pcbMostrar = colaReadyDequeue(colaReady);
        sem_post(&mutexReady);
        mostrarMetricasDeEstado(logger,pcbMostrar);
    }

}*/

/*int main() {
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
    pcb.estadoActual = EXEC;

    PCB pcb1;
    pcb1.PID = 888;
    pcb1.PC = 10;
    for (int i = 0; i < 5; i++) {
        pcb1.ME[i] = malloc(sizeof(Estado));
        pcb1.ME[i]->tipo = i;
        pcb1.ME[i]->cantidadDeVecesQueEntro = i + 2;  // 2, 3, 4, 5
        pcb1.MT[i] = (i + 2) * 10;  // 20, 30, 40, 50
    }
    pcb1.estadoActual = EXEC;

    PCB pcb2;
    pcb2.PID = 000;
    pcb2.PC = 1;
    for (int i = 0; i < 5; i++) {
        pcb2.ME[i] = malloc(sizeof(Estado));
        pcb2.ME[i]->tipo = i;
        pcb2.ME[i]->cantidadDeVecesQueEntro = i + 3;  // 3, 4, 5, 6
        pcb2.MT[i] = (i + 3) * 10;  // 30, 40, 50, 60
    }
    pcb2.estadoActual = EXEC;

    colaExit=getColaExit();
    sem_init(&semaforoColaExit, 0, 0);

    colaExitEnqueue(colaExit,pcb);
    colaExitEnqueue(colaExit,pcb1);
    colaExitEnqueue(colaExit,pcb2);
    sem_post(&semaforoColaExit);
    sem_post(&semaforoColaExit);
    sem_post(&semaforoColaExit);
    sem_init(&mutexReady, 0, 1);
    sem_init(&mutexNew, 0, 1);
    sem_init(&mutexExit, 0, 1);

    LiberarPCB* arg = malloc(sizeof(LiberarPCB));
    arg->IP = "hola";
    arg->PUERTO = "mundo";
    arg->logLevel = 0;
    planificacionLargoPlazoLiberar(arg);

    int val;
    sem_getvalue(&semaforoSeLiberoMemoria, &val);
    printf("Valor del semáforo: %d\n", val);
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

