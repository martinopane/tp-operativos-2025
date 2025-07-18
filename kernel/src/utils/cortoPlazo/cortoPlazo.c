#include "cortoPlazo.h"

void* planificaionCortoPlazo(void* arg){
    CortoPlazo  cortoPlazo = *( CortoPlazo*) arg;
    Interrupt* datosInterrupt = cortoPlazo.datosInterrupt;
    int socketDispatch = cortoPlazo.socketDispatch;

    handshake* saludo = recibirHandshake(socketDispatch,ver);
    bool iniciarProceso = false;
    PCB* pcbDeque;
    
    while(1){

        MandarCPU mandarCPU;

        if(!iniciarProceso){
            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            pcbDeque = colaReadyDequeue(colaReady);
            sem_post(&mutexReady);

            cambioDeEstado(pcbDeque,EXEC);
            temporal_resume(pcbDeque->tiempoEjecucionCPU);
        }

        if (strcmp(protocoloReady, "SRT") == 0) { //? Deberiamos discriminar o estaria bueno q sean el mismo?
        
            mandarCPU = mandarACPUInterrupt(pcbDeque,socketDispatch,datosInterrupt); 
        }  
        else{
        
            mandarCPU = mandarACPU(pcbDeque,socketDispatch); 
        } 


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
            calculoEstimadoRafaga(mandarCPU.pcb);
            printf("rafaga de pid: %d es %f", mandarCPU.pcb->PID, mandarCPU.pcb->rafagaEstimada);
            fflush(stdout);
            datosSyscallIO datosIO=recibirParametrosIO(socketDispatch, mandarCPU.pcb);
            INTERRUPCION_IO(datosIO);
            //Ejecutar IO
            iniciarProceso = false;
        }
        else if(strcmp(mandarCPU.motivo, "INIT_PROC") == 0){
            syscallRecibida(mandarCPU.pcb, "INIT_PROC");
            Proceso* procesoAIniciar = recibirParametrosINIT_PROC(socketDispatch);
            init_proc(procesoAIniciar);
            pcbDeque = mandarCPU.pcb;
            iniciarProceso = true;
        }
        else if(strcmp(mandarCPU.motivo, "DUMP_MEMORY") == 0){
            syscallRecibida(mandarCPU.pcb, "DUMP_MEMORY");
            calculoEstimadoRafaga(mandarCPU.pcb);

            DUMP_MEMORY(mandarCPU.pcb);

            iniciarProceso = false;
        }
        else {
            printf("Motivo no valido"); fflush (stdout);
        }
        
    }

    return NULL;
}

void* hiloInterrupt(void* arg){

    ListaInterrupt* aInterrumpir = listaDeInterrupt;
    char* aux = malloc(sizeof(aInterrumpir->datosInterrupt->nombreCPU));

    strcpy(aux, aInterrumpir->datosInterrupt->nombreCPU);

    while(1){
        sem_wait(&esperaInterrupt);
        printf("Hilo interrupt"); fflush(stdout);

        sem_wait(&semaforoColaReady);
            sem_wait(&mutexInterrupt);
            if(aInterrumpir->datosInterrupt->inProcess){
                printf("cpu en proceso \n");
                sem_wait(&mutexReady);
                if(colaReady->primero->datoPCB->rafagaEstimada < aInterrumpir->datosInterrupt->pcbEjecutandose->rafagaEstimada){
                    bool aviso = true;
                    printf("va a interrumpir \n");
                    int bytes = send(aInterrumpir->datosInterrupt->socketInterrupt,&aviso,sizeof(bool),0);
                    if(bytes <= 0){
                        printf("Cerro send we"); fflush(stdout);
                    }
                }
                sem_post(&mutexReady);
            }
            sem_post(&semaforoColaReady);
            sem_post(&mutexInterrupt);

        aInterrumpir = aInterrumpir->sig;
        while(strcmp(aux, aInterrumpir->datosInterrupt->nombreCPU) != 0){
            sem_wait(&semaforoColaReady);
            sem_wait(&mutexInterrupt);
            aInterrumpir = aInterrumpir->sig;
            if(aInterrumpir->datosInterrupt->inProcess){

                sem_wait(&mutexReady);
                if(colaReady->primero->datoPCB->rafagaEstimada < aInterrumpir->datosInterrupt->pcbEjecutandose->rafagaEstimada){
                    bool aviso = true;
                    printf("va a interrumpir \n");
                    int bytes = send(aInterrumpir->datosInterrupt->socketInterrupt,&aviso,sizeof(bool),0);
                    if(bytes <= 0){
                        printf("Cerro send we"); fflush(stdout);
                    }
                }
                sem_post(&mutexReady);
            }
            sem_post(&semaforoColaReady);
            sem_post(&mutexInterrupt);
        }
    }
}
