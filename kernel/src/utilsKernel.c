#include "main.h"
#define ver "v1.0"

ColaNew* colaNew = NULL;  
sem_t semaforoColaNew;
sem_t mutexNew;

ColaReady* colaReady = NULL;    
sem_t semaforoColaReady;
sem_t mutexReady;

ColaExit* colaExit = NULL;
sem_t semaforoColaExit;
sem_t mutexExit;

sem_t semaforoSeLiberoMemoria;

hilo_servidor* inicializar_hilo_servidor(char* puerto,t_log* log){
    hilo_servidor* kernelHilo = malloc(sizeof(hilo_servidor));
    kernelHilo->PUERTO = puerto;
    kernelHilo->logger = log;
    return kernelHilo;
}

void* funcion_servidor(void* arg){

    //Saco la info de la struct
        hilo_servidor hiloServidor = *(hilo_servidor*) arg;
        t_log* log = hiloServidor.logger;
        char* puerto = hiloServidor.PUERTO;
        free(arg);

    //Lo mismo que estaba antes, solo qie en una funcion
        int kernel_fd = iniciar_servidor(puerto,log);
        log_info(log, "Kernel listo para recibir al cliente");
        
        while (1) {
            int cliente_fd = esperar_cliente(kernel_fd,log); 

            if (cliente_fd == -1) {
                continue; 
            }

            datos_atender_cliente* cliente = malloc(sizeof(datos_atender_cliente));
            cliente->cliente_fd = cliente_fd;
            cliente->logger = log;
            cliente->version = ver;

            pthread_t threadServidor;
            pthread_create(&threadServidor, NULL, atender_cliente, cliente);
            pthread_detach(threadServidor);
        }

}

void* funcion_servidorCPU(void* arg){

    //Saco la info de la struct
        hilo_servidorCPU hiloServidor = *(hilo_servidorCPU*) arg;
        free(arg);

        t_log* log;

        //Conecto dispatch e interrupt
        int kernelDispatch_fd = iniciar_servidor(hiloServidor.PUERTODISPATCH,log);
        int kernelInterrupt_fd = iniciar_servidor(hiloServidor.PUERTOINTERRUPT,log);
        
        while (1) {
            int clienteDispatch_fd = esperar_cliente(kernelDispatch_fd,log); 
            int clienteInterrupt_fd = esperar_cliente(kernelInterrupt_fd,log); 

            if (clienteDispatch_fd == -1 && clienteInterrupt_fd == -1) {
                continue; 
            }

            CortoPlazo* cortoPlazo = malloc(sizeof(CortoPlazo));
            cortoPlazo->protocolo = hiloServidor.protocolo;
            cortoPlazo->socketDispatch = kernelDispatch_fd;
            cortoPlazo->socketInterrupt = kernelInterrupt_fd;

            pthread_t threadServidorCPU;
            pthread_create(&threadServidorCPU, NULL, planificaionCortoPlazo, cortoPlazo);
            pthread_detach(threadServidorCPU);
        }

}


void *conectar_kernel_memoria(void *arg){

    int conexionMemoria;
    char* ipMemoria;
    char* puertoMemoria;
       //TODO: char* valorMemoria;

    ipMemoria = config_get_string_value(arg, "IP_MEMORIA");
    puertoMemoria = config_get_string_value(arg, "PUERTO_MEMORIA");
        //TODO: valorMemoria = config_get_string_value(arg, "CLAVE");

    conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);

    //paquete(conexionMemoria);
    int confirmacion = mandarHandshake("KERNEL","bidireccional",ver,conexionMemoria);
    switch (confirmacion) {
        case 1:
            printf("Conexion exitosa!!!\n");
            break;
        case 0:
            printf("Esta mal el header\n");
            break;
        case -1:
            printf("Versiones incompatibles\n");
            break;
        default:
            printf("Error exception: Error desconocido a la hora de mandar el handshake\n");
            break;
    }

    liberar_conexion(conexionMemoria);

    return NULL;
}

void* planificacionLargoPlazoMemoria(void* arg){
    ProcesoReady  procesoReady = *( ProcesoReady*) arg;
    char* IPMEMORIA = procesoReady.IP;
    char* PUERTOMEMORIA = procesoReady.PUERTO;
    char* protocoloNew = procesoReady.tipoDeProtocoloNew;
    char* protocoloReady = procesoReady.tipoDeProtocoloReady;
    free(arg);
    
    int inicializarPID = 1;

    while(1){
        sem_wait(&semaforoColaNew);
        sem_wait(&mutexNew);
        SubColaNew* procesoActual = colaNewDequeue(colaNew);
        sem_post(&mutexNew);

        PCB pcbActual = procesoActual->datoPCB;

        bool hayEspacio = preguntarEspacioMemoria(procesoActual->proceso,IPMEMORIA,PUERTOMEMORIA);

        if (strcmp(protocoloNew, "FIFO") == 0) {
            while(!hayEspacio){
                sem_wait(&semaforoSeLiberoMemoria);
                hayEspacio = preguntarEspacioMemoria(procesoActual->proceso, IPMEMORIA,PUERTOMEMORIA);
            }
        } 
        else if (strcmp(protocoloNew, "PMCP") == 0) {
            while(!hayEspacio){
                sem_wait(&mutexNew);
                orderedInsertColaNew(colaNew, procesoActual);
                sem_post(&mutexNew);
                sem_post(&semaforoColaNew);
                sem_wait(&semaforoSeLiberoMemoria);
                sem_wait(&semaforoColaNew);
                sem_wait(&mutexNew);
                procesoActual = colaNewDequeue(colaNew);
                sem_post(&mutexNew);
                pcbActual = procesoActual->datoPCB;
                hayEspacio = preguntarEspacioMemoria(procesoActual->proceso, IPMEMORIA,PUERTOMEMORIA);
            }
        }

        pcbActual.PID = inicializarPID;
        inicializarPID++;
        pcbActual.PC=0;
        for (int i = 0; i < 5; i++) {
            
            pcbActual.MT[i] = 0;
        }
        for (int i = 0; i < 5; i++) {
            pcbActual.ME[i] = malloc(sizeof(Estado));
            pcbActual.ME[i]->tipo = i;
            pcbActual.ME[i]->cantidadDeVecesQueEntro = 0;
        }
        pcbActual.ME[NEW]->cantidadDeVecesQueEntro++;
        pcbActual.ME[READY]->cantidadDeVecesQueEntro++;
        pcbActual.estadoActual = READY;

        if (strcmp(protocoloReady, "FIFO") == 0) {
            sem_wait(&mutexReady);
            colaReadyEnqueue(colaReady, pcbActual);
            sem_post(&mutexReady);
            sem_post(&semaforoColaReady);
        }
        else if ((strcmp(protocoloReady, "SJF") == 0) || (strcmp(protocoloReady, "SRT") == 0)) {
            sem_wait(&mutexReady);
            orderedInsertColaReady(colaReady, pcbActual);
            sem_post(&mutexReady);
            sem_post(&semaforoColaReady);
        }

        free(procesoActual);
    }
}

void* planificaionCortoPlazo(void* arg){
    CortoPlazo  cortoPlazo = *( CortoPlazo*) arg;
    char* protocolo = cortoPlazo.protocolo;
    int socketInterrupt = cortoPlazo.socketInterrupt;
    int socketDispatch = cortoPlazo.socketDispatch;
    free(arg);

    handshake* saludo = recibirHandshake(socketDispatch,ver);

    if (strcmp(protocolo, "SRT") == 0) {
        while(1){

        }
    }

    else{
        while(1){

            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            PCB pcbDeque = colaReadyDequeue(colaReady);
            sem_post(&mutexReady);

            pcbDeque.MT[EXEC]++;
            int bytes = 0;
            void* aMandar = serializar_pcb(&pcbDeque,&bytes);
            send(socketDispatch,aMandar,bytes,0);

            void* buffer = NULL;
            recv(socketDispatch, buffer, bytes, 0);
            PCB pcb = *deserializar_pcb(buffer);

            if(0 /*Va a susp*/){
                //Mediano plazo
            }
            else if(pcb.estadoActual == EXIT){
                pcb.MT[EXIT]++;
                sem_wait(&mutexExit);
                colaExitEnqueue(colaExit,pcb);
                sem_post(&mutexExit);
                sem_post(&semaforoColaExit);
            }
            else if(pcb.estadoActual == READY){
                pcb.MT[READY]++;

                if(strcmp(protocolo, "FIFO") == 0){
                    sem_wait(&mutexReady);
                    colaReadyEnqueue(colaReady,pcb);
                    sem_post(&mutexReady);
                    sem_post(&semaforoColaReady);
                }
                else if(strcmp(protocolo, "SJF") == 0){
                    sem_wait(&mutexReady);
                    orderedInsertColaReady(colaReady,pcb);
                    sem_post(&mutexReady);
                    sem_post(&semaforoColaReady);
                }

            }
            

        }
    }
}

void* planificacionLargoPlazoLiberar(void* arg){
    LiberarPCB liberarPCB = *(LiberarPCB*)arg;
    free(arg);

    t_log* logger = log_create("kernel.log","loggerExit",1,liberarPCB.logLevel);

    while(1){
        sem_wait(&semaforoColaExit);
        sem_wait(&mutexExit);
        PCB pcb = colaExitDequeue(colaExit);
        sem_post(&mutexExit);
        //mandarPCBALiberar(liberarPCB.IP,liberarPCB.PUERTO,pcb);
        mostrarMetricasDeEstado(logger,pcb);

        int val;
        sem_getvalue(&semaforoSeLiberoMemoria, &val);
        if(val == 0){
            sem_post(&semaforoSeLiberoMemoria);
        }
    }
    free(liberarPCB.IP);
    free(liberarPCB.PUERTO);
}
void mostrarMetricasDeEstado(t_log* logger,PCB pcb){

    log_trace(logger, "Metricas de estado de PID: %d\n", pcb.PID);

        log_trace(logger, "Veces que entro a NEW: %d", pcb.ME[NEW]->cantidadDeVecesQueEntro);
        log_trace(logger, "Tiempo en NEW: %d\n", pcb.MT[NEW]);

        log_trace(logger, "Veces que entro a READY: %d", pcb.ME[READY]->cantidadDeVecesQueEntro);
        log_trace(logger, "Tiempo en READY: %d\n", pcb.MT[READY]);

        log_trace(logger, "Veces que entro a SUSP: %d", pcb.ME[SUSP]->cantidadDeVecesQueEntro);
        log_trace(logger, "Tiempo en SUSP: %d\n", pcb.MT[SUSP]);

        log_trace(logger, "Veces que entro a EXEC: %d", pcb.ME[EXEC]->cantidadDeVecesQueEntro);
        log_trace(logger, "Tiempo en EXEC: %d\n", pcb.MT[EXEC]);

        log_trace(logger, "Veces que entro a EXIT: %d", pcb.ME[EXIT]->cantidadDeVecesQueEntro);
        log_trace(logger, "Tiempo en EXIT: %d\n", pcb.MT[EXIT]);
}
void mandarPCBALiberar(char* IP, char* PUERTO,PCB pcb){

    int socket = crear_conexion(IP,PUERTO);
    int respuesta = mandarHandshake("Kernel","Emisor", ver,socket);
    if(respuesta != 1){
        t_log* logger = log_create("kernel.log","logErrorHandshake",1,LOG_LEVEL_ERROR);
        log_error(logger,"Algo malio sal al intentar liberar el PCB");
        close(socket);
    }
    else{

        int bytes = 0;
        void* aMandar = serializar_pcb(&pcb,&bytes);
        send(socket,aMandar,bytes,0);
        close(socket);
        free(aMandar);
    }

}

ColaNew* getColaNew(){

    ColaNew* colaNewReturn = malloc(sizeof(ColaNew));
    colaNewReturn->primero = NULL;
    colaNewReturn->ultimo = NULL;

    return colaNewReturn;
}

SubColaNew* colaNewDequeue(ColaNew* colaNewDequeue) {
    
    if(colaNewDequeue->primero == NULL) {
        return NULL;
    }
    else {
        SubColaNew* subColaNewReturn = colaNewDequeue->primero;
        colaNewDequeue->primero = subColaNewReturn->siguiente;
        return subColaNewReturn;
    }
}

void colaNewEnqueue(ColaNew* colaNewEnqueue,PCB pcb, Proceso proceso) {

    SubColaNew* subColaNewEnqueue = malloc(sizeof(SubColaNew));
    subColaNewEnqueue->datoPCB = pcb;
    subColaNewEnqueue->proceso = proceso;
    subColaNewEnqueue->siguiente = NULL;

    if(colaNewEnqueue->primero == NULL) {
        colaNewEnqueue->primero = subColaNewEnqueue;
        colaNewEnqueue->ultimo = subColaNewEnqueue;
    }
    else{
        colaNewEnqueue->ultimo->siguiente = subColaNewEnqueue;
        colaNewEnqueue->ultimo = subColaNewEnqueue;
    }
}

void orderedInsertColaNew(ColaNew*,SubColaNew*){}

ColaReady* getColaReady(){

    ColaReady* colaReadyReturn = malloc(sizeof(ColaReady));
    colaReadyReturn->primero = NULL;
    colaReadyReturn->ultimo = NULL;

    return colaReadyReturn;
}

void colaReadyEnqueue(ColaReady* colaReadyEnqueue,PCB pcb){

    SubColaReady* subColaReadyEnqueue = malloc(sizeof(SubColaReady));
    subColaReadyEnqueue->datoPCB = pcb;
    subColaReadyEnqueue->siguiente = NULL;

    if(colaReadyEnqueue->primero == NULL) {
        colaReadyEnqueue->primero = subColaReadyEnqueue;
        colaReadyEnqueue->ultimo = subColaReadyEnqueue;
    }
    else{
        colaReadyEnqueue->ultimo->siguiente = subColaReadyEnqueue;
        colaReadyEnqueue->ultimo = subColaReadyEnqueue;
    }
}

PCB colaReadyDequeue(ColaReady* colaReadyDequeue) {
    SubColaReady* subColaReadyReturn = colaReadyDequeue->primero;
    colaReadyDequeue->primero = subColaReadyReturn->siguiente;
    PCB pcbADevolver = subColaReadyReturn->datoPCB;
    free(subColaReadyReturn);
    return pcbADevolver;
}

void orderedInsertColaReady(ColaReady*, PCB){}
bool preguntarEspacioMemoria(Proceso,char* IP, char* PUERTO){ return true;}

ColaExit* getColaExit(){

    ColaExit* colaExitReturn = malloc(sizeof(ColaExit));
    colaExitReturn->primero = NULL;
    colaExitReturn->ultimo = NULL;

    return colaExitReturn;
}

void colaExitEnqueue(ColaExit* colaExitEnqueue,PCB pcb){

    SubColaExit* subColaExitEnqueue = malloc(sizeof(SubColaExit));
    subColaExitEnqueue->datoPCB = pcb;
    subColaExitEnqueue->siguiente = NULL;

    if(colaExitEnqueue->primero == NULL) {
        colaExitEnqueue->primero = subColaExitEnqueue;
        colaExitEnqueue->ultimo = subColaExitEnqueue;
    }
    else{
        colaExitEnqueue->ultimo->siguiente = subColaExitEnqueue;
        colaExitEnqueue->ultimo = subColaExitEnqueue;
    }
}

PCB colaExitDequeue(ColaExit* colaExitDequeue) {
    
    SubColaExit* subColaExitReturn = colaExitDequeue->primero;
    colaExitDequeue->primero = subColaExitReturn->siguiente;
    PCB pcbADevolver = subColaExitReturn->datoPCB;
    free(subColaExitReturn);
    return pcbADevolver;
    
}

