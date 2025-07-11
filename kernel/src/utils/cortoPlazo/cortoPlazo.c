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
        printf("motivo recibido: %s\n ", mandarCPU.motivo); fflush(stdout);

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
    while(1){
        //sem_wait(&mutexInterrupt);
        aInterrumpir = aInterrumpir->sig;
        if(aInterrumpir->datosInterrupt->inProcess){

            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            if(colaReady->primero->datoPCB->rafagaEstimada < aInterrumpir->datosInterrupt->pcbEjecutandose->rafagaEstimada){
                printf("Va a mandar msj Interrufp"); fflush(stdout);
                uint32_t mensajeInterrumpir = 100;
                send(aInterrumpir->datosInterrupt->socketInterrupt,&mensajeInterrumpir,sizeof(mensajeInterrumpir),0);
            }
            sem_post(&mutexReady);
            sem_post(&semaforoColaReady);
        }
        //sem_post(&mutexInterrupt);
    }
}
