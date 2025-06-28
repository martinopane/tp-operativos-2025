#include "utilsColas.h"

ColaNew* getColaNew(){

    ColaNew* colaNewReturn = malloc(sizeof(ColaNew));
    colaNewReturn->primero = NULL;
    colaNewReturn->ultimo = NULL;

    return colaNewReturn;
}

void ponerPrimero(ColaNew* colaNew, Proceso* proceso){

    SubColaNew* aux = malloc(sizeof(SubColaNew));
    aux->proceso=proceso;
    aux->siguiente = colaNew->primero;
    colaNew->primero = aux;

}

Proceso* colaNewDequeue(ColaNew* colaNewDequeue) {
    
    SubColaNew* aux = colaNewDequeue->primero;
    Proceso* procesoReturn = aux->proceso;
    colaNewDequeue->primero = aux->siguiente;
    free(aux);
    return procesoReturn;
}

void colaNewEnqueue(ColaNew* colaNewEnqueue, Proceso* proceso) {

    SubColaNew* subColaNewEnqueue = malloc(sizeof(SubColaNew));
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

void orderedInsertColaNew(ColaNew* colaNewEnqueue, Proceso* proceso){
    SubColaNew *subcolaActual = colaNewEnqueue->primero;
    SubColaNew *subcolaAnterior = NULL;
    SubColaNew *aux = malloc(sizeof(SubColaNew));
    aux->proceso = proceso;
    aux->siguiente = NULL;

    // Lista vacía
    if (colaNewEnqueue->primero == NULL) {
        colaNewEnqueue->primero = aux;
        colaNewEnqueue->ultimo = aux;
        return;
    }

    // Insertar al inicio si el proceso es más pequeño
    if (subcolaActual->proceso->tamanio > proceso->tamanio) {
        aux->siguiente = subcolaActual;
        colaNewEnqueue->primero = aux;
        return;
    }

    // Insertar en medio o final
    subcolaAnterior = subcolaActual;
    subcolaActual = subcolaActual->siguiente;

    while (subcolaActual != NULL) {
        if (subcolaActual->proceso->tamanio > proceso->tamanio) {
            aux->siguiente = subcolaActual;
            subcolaAnterior->siguiente = aux;
            return;
        }
        subcolaAnterior = subcolaActual;
        subcolaActual = subcolaActual->siguiente;
    }

    // Insertar al final
    subcolaAnterior->siguiente = aux;
    colaNewEnqueue->ultimo = aux;
}


ColaReady* getColaReady(){

    ColaReady* colaReadyReturn = malloc(sizeof(ColaReady));
    colaReadyReturn->primero = NULL;
    colaReadyReturn->ultimo = NULL;

    return colaReadyReturn;
}

void colaReadyEnqueue(ColaReady* colaReadyEnqueue,PCB* pcb){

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

PCB* colaReadyDequeue(ColaReady* colaReadyDequeue) {
    SubColaReady* subColaReadyReturn = colaReadyDequeue->primero;
    colaReadyDequeue->primero = subColaReadyReturn->siguiente;
    PCB* pcbADevolver = subColaReadyReturn->datoPCB;
    free(subColaReadyReturn);
    return pcbADevolver;
}

void orderedInsertColaReady(ColaReady* colaNewEnqueue, PCB* pcb){
    SubColaReady *subcolaActual = colaNewEnqueue->primero;
    SubColaReady *subcolaAnterior = NULL;
    SubColaReady *aux = malloc(sizeof(SubColaReady));
    aux->datoPCB = pcb;
    aux->siguiente = NULL;

    // Lista vacía
    if (colaNewEnqueue->primero == NULL) {
        colaNewEnqueue->primero = aux;
        colaNewEnqueue->ultimo = aux;
        return;
    }

    // Insertar al inicio si el proceso es más pequeño
    if (subcolaActual->datoPCB->rafagaEstimada > pcb->rafagaEstimada) {
        aux->siguiente = subcolaActual;
        colaNewEnqueue->primero = aux;
        return;
    }

    // Insertar en medio o final
    subcolaAnterior = subcolaActual;
    subcolaActual = subcolaActual->siguiente;

    while (subcolaActual != NULL) {
        if (subcolaActual->datoPCB->rafagaEstimada > pcb->rafagaEstimada) {
            aux->siguiente = subcolaActual;
            subcolaAnterior->siguiente = aux;
            return;
        }
        subcolaAnterior = subcolaActual;
        subcolaActual = subcolaActual->siguiente;
    }

    // Insertar al final
    subcolaAnterior->siguiente = aux;
    colaNewEnqueue->ultimo = aux;
}


ColaExit* getColaExit(){

    ColaExit* colaExitReturn = malloc(sizeof(ColaExit));
    colaExitReturn->primero = NULL;
    colaExitReturn->ultimo = NULL;

    return colaExitReturn;
}

void colaExitEnqueue(ColaExit* colaExitEnqueue,PCB* pcb){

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

PCB* colaExitDequeue(ColaExit* colaExitDequeue) {
    
    SubColaExit* subColaExitReturn = colaExitDequeue->primero;
    colaExitDequeue->primero = subColaExitReturn->siguiente;
    PCB* pcbADevolver = subColaExitReturn->datoPCB;
    free(subColaExitReturn);
    return pcbADevolver;
    
}

void aniadirLista(ListaInterrupt** listaDeInterrupt, Interrupt* interrupt) {
    ListaInterrupt* nuevoNodo = malloc(sizeof(ListaInterrupt));
    nuevoNodo->datosInterrupt = interrupt;

    if (*listaDeInterrupt == NULL) {
        // Lista vacía: crear el primer nodo circular
        *listaDeInterrupt = nuevoNodo;
        nuevoNodo->sig = nuevoNodo;
    } else {
        // Insertar después del primer nodo
        nuevoNodo->sig = (*listaDeInterrupt)->sig;
        (*listaDeInterrupt)->sig = nuevoNodo;
    }
}