#include "main.h"
#define ver "v1.0"

void* planificacionLargoPlazoMemoria(void* arg){

    void (*estrategiaDeEncolado)(ColaReady*, PCB);
    if(strcmp(protocoloReady, "FIFO") == 0){
        estrategiaDeEncolado = colaReadyEnqueue;
    }
    else{
        estrategiaDeEncolado = orderedInsertColaReady;
    }

    if (strcmp(protocoloNew, "FIFO") == 0){
        free(arg);

        while(1){

            sem_wait(&mutexSuspReady);
            while(!queue_is_empty(colaSuspReady)){
                sem_post(&mutexSuspReady);

                sem_wait(&semaforoSuspReady);
                sem_wait(&mutexSuspReady);
                PCB* pcbActual = queue_pop(colaSuspReady);
                sem_post(&mutexSuspReady);

                bool hayEspacio = preguntarEspacioMemoria(pcbActual->proceso,IPMemoria,puertoMemoria);

                while(!hayEspacio){
                    sem_wait(&semaforoSeLiberoMemoria);
                    hayEspacio = preguntarEspacioMemoria(pcbActual->proceso, IPMemoria,puertoMemoria);
                }
                sem_post(&semaforoSeLiberoMemoria); //Si me aceptaron el anterior, puede que quede algo de memoria

                cambioDeEstado(pcbActual, READY);
                sem_wait(&mutexReady);
                estrategiaDeEncolado(colaReady, *pcbActual);
                sem_post(&mutexReady);
                sem_post(&semaforoColaReady);

                sem_wait(&mutexSuspReady);
            }

            while(queue_is_empty(colaSuspReady)){
                sem_post(&mutexSuspReady);

                sem_wait(&semaforoColaNew);
                sem_wait(&mutexNew);
                Proceso* procesoActual = colaNewDequeue(colaNew);
                sem_post(&mutexNew);

                bool hayEspacio = preguntarEspacioMemoria(procesoActual,IPMemoria,puertoMemoria);

                if(!hayEspacio){
                    sem_wait(&mutexNew);
                    ponerPrimero(colaNew, procesoActual);
                    sem_post(&mutexNew);
                    sem_post(&semaforoColaNew);
                }
                else{
                    sem_post(&semaforoSeLiberoMemoria); //Si me aceptaron el anterior, puede que quede algo de memoria

                    insertarEnReady(estrategiaDeEncolado, procesoActual);
                }
                sem_wait(&mutexSuspReady);
            }
            sem_post(&mutexSuspReady);
        }
    }
    else if (strcmp(protocoloNew, "PMCP") == 0){
        pthread_t hiloRecienIngresados;
        pthread_create(&hiloRecienIngresados,NULL,recienIngresados,arg);

        while(1){

            sem_wait(&mutexSuspReady);
            while(!queue_is_empty(colaSuspReady)){
                sem_post(&mutexSuspReady);

                sem_wait(&semaforoSuspReady);
                sem_wait(&mutexSuspReady);
                Proceso* procesoActual = queue_pop(colaSuspReady);
                sem_post(&mutexSuspReady);

                bool hayEspacio = preguntarEspacioMemoria(procesoActual,IPMemoria,puertoMemoria);

                while(!hayEspacio){
                    sem_wait(&semaforoSeLiberoMemoria);
                    hayEspacio = preguntarEspacioMemoria(procesoActual, IPMemoria,puertoMemoria);
                }
                sem_post(&semaforoSeLiberoMemoria); //Si me aceptaron el anterior, puede que quede algo de memoria

                insertarEnReady(estrategiaDeEncolado, procesoActual);

                sem_wait(&mutexSuspReady);
            }

            while(queue_is_empty(colaSuspReady)){
                sem_post(&mutexSuspReady);

                    Proceso* procesoActual;
                    bool hayEspacio;

                    int val;
                    sem_getvalue(&semaforoColaRecienIngresados, &val);
                    while(val != 0){
                        sem_getvalue(&semaforoColaRecienIngresados, &val);
                    }

                    sem_wait(&semaforoColaNew);
                    sem_wait(&mutexNew);
                    procesoActual = colaNewDequeue(colaNew);
                    sem_post(&mutexNew);

                    hayEspacio = preguntarEspacioMemoria(procesoActual,IPMemoria,puertoMemoria);
                    
                    if(hayEspacio){
                        sem_post(&semaforoSeLiberoMemoria); //Si me aceptaron el anterior, puede que quede algo de memoria

                        insertarEnReady(estrategiaDeEncolado, procesoActual);
                    }
                    else{
                        sem_wait(&mutexNew);
                        orderedInsertColaNew(colaNew, procesoActual);
                        sem_post(&mutexNew);
                        sem_post(&semaforoColaNew);
                    }
                    
                    sem_wait(&mutexSuspReady);
                }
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

    void (*estrategiaDeEncolado)(ColaReady*, PCB);
    if(strcmp(protocoloReady, "FIFO") == 0){
        estrategiaDeEncolado = colaReadyEnqueue;
    }
    else{
        estrategiaDeEncolado = orderedInsertColaReady;
    }

    while(1){

        sem_wait(&semaforoColaRecienIngresados);
        sem_wait(&mutexRecienIngresados);
        Proceso* procesoActual = colaNewDequeue(colaRecienIngresados);
        sem_post(&mutexRecienIngresados);

        sem_wait(&mutexNew);
        
        if(colaNew->primero->proceso->tamanio < procesoActual->tamanio){

            orderedInsertColaNew(colaNew, procesoActual);
            sem_post(&mutexNew);
            sem_post(&semaforoColaNew);
        }
        else{
            sem_post(&mutexNew);

            int inicializarPID = preguntarEspacioMemoria(procesoActual, IPMemoria,puertoMemoria);

            if(inicializarPID == 0){
                sem_wait(&mutexNew);
                orderedInsertColaNew(colaNew, procesoActual);
                sem_post(&mutexNew);
                sem_post(&semaforoColaNew);
            }
            else{
                insertarEnReady(estrategiaDeEncolado, procesoActual);
            }
        }
    }
}

void insertarEnReady(void (*estrategia)(ColaReady*, PCB), Proceso* proceso){

    PCB pcbActual = inicializarPCB(rafagaEstimadaInicial, proceso);
    cambioDeEstado(&pcbActual, READY);
    sem_wait(&mutexReady);
    estrategia(colaReady, pcbActual);
    sem_post(&mutexReady);
    sem_post(&semaforoColaReady);

}

int preguntarEspacioMemoria(Proceso* proceso,char* IP, char* PUERTO){ 

    // int socketMemoria = crear_conexion(IP,PUERTO);
    // int confirmacion = mandarHandshake("Kernel","Bidireccional",ver,socketMemoria);
    // int buffer;

    // if(confirmacion != 1){
    //     t_log* logger = log_create("kernel.log","logErrorHandshake",1,LOG_LEVEL_ERROR);
    //     log_error(logger,"Algo malio sal al intentar liberar el PCB");
    //     log_destroy(logger);
    //     close(socketMemoria);
    //     buffer = 0;
    // }
    // else{
    //     uint32_t bytes = 0;
    //     void* aMandar = serializar_proceso(proceso,&bytes);
    //     send(socketMemoria,aMandar,bytes,0);
    //     free(aMandar);

    //     recv(socketMemoria, &buffer, sizeof(int), 0);
    //     close(socketMemoria);
    // }

    //return buffer;
    return 1;
}

//!================================================================================================================

void* planificacionLargoPlazoLiberar(void* arg){

    t_log* logger = log_create("kernel.log","loggerExit",1,logLevel);

    while(1){
        sem_wait(&semaforoColaExit);
        sem_wait(&mutexExit);
        PCB pcb = colaExitDequeue(colaExit);
        sem_post(&mutexExit);
        
        mandarPCBALiberar(IPMemoria,puertoMemoria,pcb.PID);

        mostrarMetricasDeEstado(logger,pcb);
        finDeProceso(pcb);

        freePCB(pcb);

        int val;
        sem_getvalue(&semaforoSeLiberoMemoria, &val);
        if(val == 0){
            sem_post(&semaforoSeLiberoMemoria);
        }
    }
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