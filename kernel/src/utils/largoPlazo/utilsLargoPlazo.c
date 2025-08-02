#include "largoPlazo.h"

void largoPlazoPMCP(void (*estrategiaDeEncolado)(ColaReady*, PCB*)){

    Proceso* procesoActual;
    bool hayEspacio;

    sem_wait(&semaforoColaNew);
    sem_wait(&mutexNew);
    procesoActual = colaNewDequeue(colaNew);
    sem_post(&mutexNew);

    hayEspacio = preguntarEspacioMemoria(procesoActual,IPMemoria,puertoMemoria, "Bidireccional");
                    
    if(hayEspacio){
         t_log* loggerWarning = log_create("kernel.log","logwarnign",1,LOG_LEVEL_WARNING);
        sem_post(&semaforoSeLiberoMemoria); //Si me aceptaron el anterior, puede que quede algo de memoria

        insertarEnReady(estrategiaDeEncolado, procesoActual);
        log_destroy(loggerWarning);
    }
    else{
        t_log* loggerWarning = log_create("kernel.log","logwarnign",1,LOG_LEVEL_WARNING);
        orderedInsertColaNew(colaNew, procesoActual);
        sem_post(&mutexNew);
        sem_post(&semaforoColaNew);
        sem_post(&esperandoLargoPlazo);
        log_destroy(loggerWarning);
    }
}

void largoPlazoFIFO(void (*estrategiaDeEncolado)(ColaReady*, PCB*)){

    sem_wait(&semaforoColaNew);
    sem_wait(&mutexNew);
    Proceso* procesoActual = colaNewDequeue(colaNew);
    sem_post(&mutexNew);

    bool hayEspacio = false;
    hayEspacio = preguntarEspacioMemoria(procesoActual,IPMemoria,puertoMemoria,"Bidireccional");



    if(!hayEspacio){
        sem_wait(&mutexNew);
        ponerPrimero(colaNew, procesoActual);
        sem_post(&mutexNew);
        sem_post(&semaforoColaNew);
        sem_post(&esperandoLargoPlazo);
    }
    else{

        sem_post(&semaforoSeLiberoMemoria); //Si me aceptaron el anterior, puede que quede algo de memoria

        insertarEnReady(estrategiaDeEncolado, procesoActual);
    }
}

void largoPlazoSuspReady(void (*estrategiaDeEncolado)(ColaReady*, PCB*)){

    sem_wait(&semaforoSuspReady);
    sem_wait(&mutexSuspReady);
    PCB* pcbActual = queue_pop(colaSuspReady);
    sem_post(&mutexSuspReady);
    bool hayEspacio = preguntarEspacioMemoria(pcbActual->proceso,IPMemoria,puertoMemoria,"DeSuspenderProceso");

    while(!hayEspacio){
        t_log* loggerWarning = log_create("kernel.log","logwarnign",1,LOG_LEVEL_WARNING);
        sem_wait(&semaforoSeLiberoMemoria);
        hayEspacio = preguntarEspacioMemoria(pcbActual->proceso, IPMemoria,puertoMemoria,"DeSuspenderProceso");
        log_destroy(loggerWarning);
    }
    sem_post(&semaforoSeLiberoMemoria); //Si me aceptaron el anterior, puede que quede algo de memoria

    cambioDeEstado(pcbActual, READY);
    sem_wait(&mutexReady);
    estrategiaDeEncolado(colaReady, pcbActual);
    sem_post(&mutexReady);
    sem_post(&semaforoColaReady);
}

void* recienIngresados(void* arg){

    void (*estrategiaDeEncolado)(ColaReady*, PCB*);
    if(strcmp(protocoloReady, "FIFO") == 0){
        estrategiaDeEncolado = colaReadyEnqueue;
    }
    else{
        estrategiaDeEncolado = orderedInsertColaReady;
    }

        sem_wait(&semaforoColaRecienIngresados);
        sem_wait(&mutexRecienIngresados);
        Proceso* procesoActual = colaNewDequeue(colaRecienIngresados);
        sem_post(&mutexRecienIngresados);

        sem_wait(&mutexNew);
        
        if(colaNew->primero != NULL && colaNew->primero->proceso->tamanio < procesoActual->tamanio){

            orderedInsertColaNew(colaNew, procesoActual);
            sem_post(&mutexNew);
            sem_post(&semaforoColaNew);
            sem_post(&esperandoLargoPlazo);
        }
        else{
            sem_post(&mutexNew);

            int inicializarPID = preguntarEspacioMemoria(procesoActual, IPMemoria,puertoMemoria,"Bidireccional");

            if(inicializarPID == 0){
                t_log* loggerWarning = log_create("kernel.log","logwarnign",1,LOG_LEVEL_WARNING);
                sem_wait(&mutexNew);
                orderedInsertColaNew(colaNew, procesoActual);
                sem_post(&esperandoLargoPlazo);
                sem_post(&mutexNew);
                sem_post(&semaforoColaNew);
                log_destroy(loggerWarning);
            }
            else{
                t_log* loggerWarning = log_create("kernel.log","logwarnign",1,LOG_LEVEL_WARNING);
                insertarEnReady(estrategiaDeEncolado, procesoActual); 
                log_destroy(loggerWarning);
            }
        }
        return NULL;
}

void insertarEnReady(void (*estrategia)(ColaReady*, PCB*), Proceso* proceso){

    PCB* pcbActual = inicializarPCB(rafagaEstimadaInicial, proceso);
    cambioDeEstado(pcbActual, READY);
    sem_wait(&mutexReady);
    estrategia(colaReady, pcbActual);
    sem_post(&mutexReady);
    sem_post(&semaforoColaReady);
    sem_post(&esperaInterrupt);

}