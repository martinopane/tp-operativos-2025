#include "main.h"
#define ver "v1.0"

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

//!================================================================================================================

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