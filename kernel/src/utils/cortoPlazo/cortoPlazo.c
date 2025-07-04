#include "cortoPlazo.h"

void* planificaionCortoPlazo(void* arg){
    CortoPlazo  cortoPlazo = *( CortoPlazo*) arg;
    Interrupt* datosInterrupt = cortoPlazo.datosInterrupt;
    int socketDispatch = cortoPlazo.socketDispatch;
    free(arg);

    handshake* saludo = recibirHandshake(socketDispatch,ver);
    bool iniciarProceso = false;
    PCB* pcbDeque;

    if (strcmp(protocoloReady, "SRT") == 0) {
        while(1){

            if(!iniciarProceso){
                sem_wait(&semaforoColaReady);
                sem_wait(&mutexReady);
                pcbDeque = colaReadyDequeue(colaReady);
                sem_post(&mutexReady);
            }

            cambioDeEstado(pcbDeque,EXEC);
            

            MandarCPU mandarCPU = mandarACPUInterrupt(pcbDeque,socketDispatch,datosInterrupt); 

            if(strcmp(mandarCPU.motivo, "REPLANIFICAR") == 0){
                
                desalojoCPU(mandarCPU.pcb);
                cambioDeEstado(mandarCPU.pcb, READY);

                sem_wait(&mutexReady);
                orderedInsertColaReady(colaReady, mandarCPU.pcb);
                sem_post(&mutexReady);
                sem_post(&semaforoColaReady);

                iniciarProceso = false;
            }
            else if(strcmp(mandarCPU.motivo, "EXIT") == 0){

                cambioDeEstado(mandarCPU.pcb, EXIT);

                sem_wait(&mutexExit);
                colaExitEnqueue(colaExit,mandarCPU.pcb);
                sem_post(&mutexExit);
                sem_post(&semaforoColaExit);

                iniciarProceso = false;
            }
            else if(strcmp(mandarCPU.motivo, "IO") == 0){
                syscallRecibida(mandarCPU.pcb, "IO");
                //recibirParametrosIO();
                    //Ejecutar IO
                iniciarProceso = false;
            }
            else if(strcmp(mandarCPU.motivo, "INIT_PROC") == 0){
                // Proceso procesoAIniciar = recibirParametrosINIT_PROC();
                // init_proc(procesoAIniciar);
                pcbDeque = mandarCPU.pcb;
                iniciarProceso = true;
            }
            else if(strcmp(mandarCPU.motivo, "DUMP_MEMORY") == 0){
                syscallRecibida(mandarCPU.pcb, "DUMP_MEMORY");

                DUMP_MEMORY(mandarCPU.pcb);

                iniciarProceso = false;
            }
        
        }
    }
    else if(strcmp(protocoloReady, "FIFO") == 0){
        while(1){

            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            PCB* pcbDeque = colaReadyDequeue(colaReady);
            sem_post(&mutexReady);

            cambioDeEstado(pcbDeque,EXEC);

            MandarCPU mandarCPU = mandarACPU(pcbDeque,socketDispatch); 

            if(strcmp(mandarCPU.motivo, "EXIT") == 0){

                cambioDeEstado(mandarCPU.pcb, EXIT);

                sem_wait(&mutexExit);
                colaExitEnqueue(colaExit,mandarCPU.pcb);
                sem_post(&mutexExit);
                sem_post(&semaforoColaExit);
            }
            else if(strcmp(mandarCPU.motivo, "IO") == 0){
                syscallRecibida(mandarCPU.pcb, "IO");
                //recibirParametrosIO();
                //Ejecutar IO
            }
            else if(strcmp(mandarCPU.motivo, "INIT_PROC") == 0){
                syscallRecibida(mandarCPU.pcb, "INIT_PROC");
                Proceso* nuevoProceso = recibirParametrosINIT_PROC();
                init_proc(nuevoProceso);
            }
            else if(strcmp(mandarCPU.motivo, "DUMP_MEMORY") == 0){

                syscallRecibida(mandarCPU.pcb, "DUMP_MEMORY");
                DUMP_MEMORY(mandarCPU.pcb);
                //Ejecutar DUMP MEMORY 
            }
        }
        return NULL;
    }
    else if(strcmp(protocoloReady, "SJF") == 0){
        while(1){

            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            PCB* pcbDeque = colaReadyDequeue(colaReady);
            sem_post(&mutexReady);

            cambioDeEstado(pcbDeque,EXEC);

            MandarCPU mandarCPU = mandarACPU(pcbDeque,socketDispatch); 

            if(strcmp(mandarCPU.motivo, "EXIT") == 0){

                cambioDeEstado(mandarCPU.pcb, EXIT);

                sem_wait(&mutexExit);
                colaExitEnqueue(colaExit,mandarCPU.pcb);
                sem_post(&mutexExit);
                sem_post(&semaforoColaExit);
            }
            else if(strcmp(mandarCPU.motivo, "IO") == 0){
                syscallRecibida(mandarCPU.pcb, "IO");
                //recibirParametrosIO();
                //Ejecutar IO
            }
            else if(strcmp(mandarCPU.motivo, "INIT_PROC") == 0){
                syscallRecibida(mandarCPU.pcb, "INIT_PROC");
                Proceso* nuevoProceso = recibirParametrosINIT_PROC();
                init_proc(nuevoProceso);
            }
            else if(strcmp(mandarCPU.motivo, "DUMP_MEMORY") == 0){

                syscallRecibida(mandarCPU.pcb, "DUMP_MEMORY");
                DUMP_MEMORY(mandarCPU.pcb);
                //Ejecutar DUMP MEMORY 
            }
        }
    }
    return NULL;
}

void* hiloInterrupt(void* arg){

    ListaInterrupt* aInterrumpir = listaDeInterrupt;
    while(1){
        sem_wait(&mutexInterrupt);
        aInterrumpir = aInterrumpir->sig;
        if(aInterrumpir->datosInterrupt->inProcess){

            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            if(colaReady->primero->datoPCB->rafagaEstimada < aInterrumpir->datosInterrupt->pcbEjecutandose->rafagaEstimada){
                uint32_t mensajeInterrumpir = 100;
                send(aInterrumpir->datosInterrupt->socketInterrupt,&mensajeInterrumpir,sizeof(mensajeInterrumpir),0);
            }
            sem_post(&mutexReady);
            sem_post(&semaforoColaReady);
        }
        sem_post(&mutexInterrupt);
    }
}
