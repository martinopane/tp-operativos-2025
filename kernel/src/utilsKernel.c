#include "main.h"
#define ver "v1.0"

ColaNew* colaRecienIngresados = NULL; 
sem_t semaforoColaRecienIngresados;
sem_t mutexRecienIngresados;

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

void* conectar_kernel_memoria(void *arg){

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
    char* IPMEMORIA = strdup(procesoReady.IP);
    char* PUERTOMEMORIA = strdup(procesoReady.PUERTO);
    char* protocoloNew = strdup(procesoReady.tipoDeProtocoloNew);
    char* protocoloReady = strdup(procesoReady.tipoDeProtocoloReady);

    if (strcmp(protocoloNew, "FIFO") == 0){
        free(arg);

        while(1){
            sem_wait(&semaforoColaNew);
            sem_wait(&mutexNew);
            Proceso procesoActual = colaNewDequeue(colaNew);
            sem_post(&mutexNew);

            int inicializarPID = preguntarEspacioMemoria(procesoActual,IPMEMORIA,PUERTOMEMORIA);

            while(!inicializarPID){
                sem_wait(&semaforoSeLiberoMemoria);
                inicializarPID = preguntarEspacioMemoria(procesoActual, IPMEMORIA,PUERTOMEMORIA);
            }

            insertarEnReady(inicializarPID, protocoloReady);
        }
    }
    else if (strcmp(protocoloNew, "PMCP") == 0){
        pthread_t hiloRecienIngresados;
        pthread_create(&hiloRecienIngresados,NULL,recienIngresados,arg);

        while(1){
            Proceso procesoActual;
            int inicializarPID;
        
            sem_wait(&semaforoColaNew);
            sem_wait(&mutexNew);
            procesoActual = colaNewDequeue(colaNew);
            sem_post(&mutexNew);

            sem_wait(&semaforoSeLiberoMemoria);

            int val;
            sem_getvalue(&semaforoColaRecienIngresados, &val);
            while(val != 0){
                sem_getvalue(&semaforoColaRecienIngresados, &val);
            }
            inicializarPID = preguntarEspacioMemoria(procesoActual,IPMEMORIA,PUERTOMEMORIA);
            

            while(!inicializarPID){

                sem_wait(&mutexNew);
                orderedInsertColaNew(colaNew, procesoActual);
                sem_post(&mutexNew);
                sem_post(&semaforoColaNew);

                sem_wait(&semaforoSeLiberoMemoria);
                sem_getvalue(&semaforoColaRecienIngresados, &val);
                while(val != 0){
                    sem_getvalue(&semaforoColaRecienIngresados, &val);
                }

                sem_wait(&semaforoColaNew);
                sem_wait(&mutexNew);
                procesoActual = colaNewDequeue(colaNew);
                sem_post(&mutexNew);

                inicializarPID = preguntarEspacioMemoria(procesoActual, IPMEMORIA,PUERTOMEMORIA);
            }

            sem_post(&semaforoSeLiberoMemoria); //Si me aceptaron el anterior, puede que quede algo de memoria

            insertarEnReady(inicializarPID, protocoloReady);
        }
    }
    else{
        t_log* logger = log_create("kernel.log","logErrorLargoPLazo",1,LOG_LEVEL_ERROR);
        log_error(logger,"Error en la planificacion de la cola NEW, protocolo invalido");
        log_destroy(logger);
        abort();
    }

}

void* recienIngresados(void* arg){
    ProcesoReady  procesoReady = *( ProcesoReady*) arg;
    char* IPMEMORIA = strdup(procesoReady.IP);
    char* PUERTOMEMORIA = strdup(procesoReady.PUERTO);
    char* protocoloNew = strdup(procesoReady.tipoDeProtocoloNew);
    char* protocoloReady = strdup(procesoReady.tipoDeProtocoloReady);
    free(arg);

    while(1){

        sem_wait(&semaforoColaRecienIngresados);
        sem_wait(&mutexRecienIngresados);
        Proceso procesoActual = colaNewDequeue(colaRecienIngresados);
        sem_post(&mutexRecienIngresados);

        sem_wait(&mutexNew);
        if(colaNew->primero->proceso.tamanio < procesoActual.tamanio){
            sem_post(&mutexNew);

            sem_wait(&mutexNew);
            orderedInsertColaNew(colaNew, procesoActual);
            sem_post(&mutexNew);
            sem_post(&semaforoColaNew);
        }
        else{
            sem_post(&mutexNew);

            int inicializarPID = preguntarEspacioMemoria(procesoActual, IPMEMORIA,PUERTOMEMORIA);

            if(inicializarPID == 0){
                sem_wait(&mutexNew);
                orderedInsertColaNew(colaNew, procesoActual);
                sem_post(&mutexNew);
                sem_post(&semaforoColaNew);
            }
            else{
                insertarEnReady(inicializarPID, protocoloReady);
            }
        }
    }
}

int insertarEnReady(int inicializarPID, char* protocoloReady){

    PCB pcbActual = inicializarPCB(inicializarPID);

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

    free(procesoActual.path);
}

PCB inicializarPCB(int PID){

    PCB pcbActual;

    pcbActual.PID = PID;
    pcbActual.PC=0;
    
    for (int i = 0; i < 5; i++) {
        pcbActual.MT[i] = 0;

        pcbActual.ME[i] = malloc(sizeof(Estado));
        pcbActual.ME[i]->tipo = i;
        pcbActual.ME[i]->cantidadDeVecesQueEntro = 0;
    }

    pcbActual.ME[NEW]->cantidadDeVecesQueEntro++;
    pcbActual.ME[READY]->cantidadDeVecesQueEntro++;
    pcbActual.estadoActual = READY;

    return pcbActual;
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
    else if(strcmp(protocolo, "FIFO") == 0){
        while(1){

            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            PCB pcbDeque = colaReadyDequeue(colaReady);
            sem_post(&mutexReady);

            pcbDeque.estadoActual = EXEC;
            pcbDeque.MT[EXEC]++;

            MandarCPU mandarCPU = mandarACPU(pcbDeque,socketDispatch); 

            if(strcmp(mandarCPU.motivo, "EXIT") == 0){

                sem_wait(&mutexExit);
                colaExitEnqueue(colaExit,mandarCPU.pcb);
                sem_post(&mutexExit);
                sem_post(&semaforoColaExit);

            }
            //Ejecuto segun los motivos que mande CPU
        }
    }
    else if(strcmp(protocolo, "SJF") == 0){
        while(1){
            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            PCB pcbDeque = colaReadyDequeue(colaReady);
            sem_post(&mutexReady);

            pcbDeque.estadoActual = EXEC;
            pcbDeque.MT[EXEC]++;

            MandarCPU mandarCPU = mandarACPU(pcbDeque,socketDispatch); 

            //Ejecuto segun los motivos que mande CPU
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
        
        mandarPCBALiberar(liberarPCB.IP,liberarPCB.PUERTO,pcb.PID);
        mostrarMetricasDeEstado(logger,pcb);
        freePCB(pcb);

        int val;
        sem_getvalue(&semaforoSeLiberoMemoria, &val);
        if(val == 0){
            sem_post(&semaforoSeLiberoMemoria);
        }
    }
    free(liberarPCB.IP);
    free(liberarPCB.PUERTO);
}

void freePCB(PCB pcb) {
    for (int i = 0; i < 5; i++) {
        if (pcb.ME[i] != NULL) {
            free(pcb.ME[i]);
        }
    }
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

void mandarPCBALiberar(char* IP, char* PUERTO,int PID){

    int socket = crear_conexion(IP,PUERTO);
    int respuesta = mandarHandshake("Kernel","Emisor", ver,socket);
    if(respuesta != 1){
        t_log* logger = log_create("kernel.log","logErrorHandshake",1,LOG_LEVEL_ERROR);
        log_error(logger,"Algo malio sal al intentar liberar el PCB");
        log_destroy(logger);
        close(socket);
    }
    else{

        send(socket,&PID,sizeof(int),0);
        close(socket);
    }

}

int preguntarEspacioMemoria(Proceso proceso,char* IP, char* PUERTO){ 

    int socketMemoria = crear_conexion(IP,PUERTO);
    int confirmacion = mandarHandshake("Kernel","Bidireccional",ver,socketMemoria);
    int buffer;

    if(confirmacion != 1){
        t_log* logger = log_create("kernel.log","logErrorHandshake",1,LOG_LEVEL_ERROR);
        log_error(logger,"Algo malio sal al intentar liberar el PCB");
        log_destroy(logger);
        close(socketMemoria);
        buffer = 0;
    }
    else{
        uint32_t bytes = 0;
        void* aMandar = serializar_proceso(&proceso,&bytes);
        send(socketMemoria,aMandar,bytes,0);
        free(aMandar);

        recv(socketMemoria, &buffer, sizeof(int), 0);
        close(socketMemoria);
    }

    return buffer;
}

MandarCPU mandarACPU(PCB pcb,int socketDispatch){
    
    send(socketDispatch,&pcb.PID,sizeof(pcb.PID),0);
    send(socketDispatch,&pcb.PC,sizeof(pcb.PC),0);

    int recvPID;
    recv(socketDispatch,&recvPID,sizeof(pcb.PID),0);

    int recvPC;
    recv(socketDispatch,&recvPC,sizeof(pcb.PC),0);

    char motivo[20];
    recv(socketDispatch,motivo,sizeof(char[20]),0);

    if(pcb.PID != recvPID)
    {
        t_log* logger = log_create("kernel.log","logErrorCPU",1,LOG_LEVEL_ERROR);
        log_error(logger,"Los PID no coinciden");
        log_destroy(logger);
        close(socketDispatch);
        abort();
    }
    
    pcb.PC=recvPC;

    MandarCPU mandarACpu;
    strcpy(mandarACpu.motivo,motivo);
    mandarACpu.pcb=pcb;

    return mandarACpu;
}