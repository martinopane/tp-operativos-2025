#include "main.h"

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