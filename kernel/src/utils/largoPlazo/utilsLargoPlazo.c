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
        log_warning(loggerWarning, "se agrego a READY");
        sem_post(&semaforoSeLiberoMemoria); //Si me aceptaron el anterior, puede que quede algo de memoria

        insertarEnReady(estrategiaDeEncolado, procesoActual);
        log_destroy(loggerWarning);
    }
    else{
        t_log* loggerWarning = log_create("kernel.log","logwarnign",1,LOG_LEVEL_WARNING);
        log_warning(loggerWarning, "No hay espacio we");
        sem_wait(&mutexNew);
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
        printf("Hay espacio en memoria hdp: %d", procesoActual->PID);fflush(stdout);
        sem_wait(&mutexNew);
        ponerPrimero(colaNew, procesoActual);
        sem_post(&mutexNew);
        sem_post(&semaforoColaNew);
        printf("Prueba de no haga post ");fflush(stdout);
        sem_post(&esperandoLargoPlazo);
    }
    else{
        printf("Hay espacio en memoria para PID: %d\n", procesoActual->PID);
fflush(stdout);

        sem_post(&semaforoSeLiberoMemoria); //Si me aceptaron el anterior, puede que quede algo de memoria

        insertarEnReady(estrategiaDeEncolado, procesoActual);
    }
}

void largoPlazoSuspReady(void (*estrategiaDeEncolado)(ColaReady*, PCB*)){

            printf("Entra");
fflush(stdout);
    sem_wait(&semaforoSuspReady);
    printf("Pasa");
fflush(stdout);
    sem_wait(&mutexSuspReady);
    printf("mutex");
fflush(stdout);
    PCB* pcbActual = queue_pop(colaSuspReady);
    sem_post(&mutexSuspReady);
            printf(" saca elemento");
fflush(stdout);
    bool hayEspacio = preguntarEspacioMemoria(pcbActual->proceso,IPMemoria,puertoMemoria,"DeSuspenderProceso");

    while(!hayEspacio){
        t_log* loggerWarning = log_create("kernel.log","logwarnign",1,LOG_LEVEL_WARNING);
                 log_warning(loggerWarning, "rechazado");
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
            printf("entra if\n"); fflush(stdout); 
        }
        else{
            printf("entra else\n"); fflush(stdout); 
            sem_post(&mutexNew);

            int inicializarPID = preguntarEspacioMemoria(procesoActual, IPMemoria,puertoMemoria,"Bidireccional");

            if(inicializarPID == 0){
                t_log* loggerWarning = log_create("kernel.log","logwarnign",1,LOG_LEVEL_WARNING);
        log_warning(loggerWarning, "Me rechazo we");
                sem_wait(&mutexNew);
                orderedInsertColaNew(colaNew, procesoActual);
                sem_post(&esperandoLargoPlazo);
                sem_post(&mutexNew);
                sem_post(&semaforoColaNew);
                log_destroy(loggerWarning);
            }
            else{
                t_log* loggerWarning = log_create("kernel.log","logwarnign",1,LOG_LEVEL_WARNING);
                 log_warning(loggerWarning, "va a ready");
                insertarEnReady(estrategiaDeEncolado, procesoActual); 
                log_destroy(loggerWarning);
            }
        }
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