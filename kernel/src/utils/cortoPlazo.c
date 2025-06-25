#include "main.h"
#define ver "v1.0"

void* planificaionCortoPlazo(void* arg){
    CortoPlazo  cortoPlazo = *( CortoPlazo*) arg;
    Interrupt* datosInterrupt = cortoPlazo.datosInterrupt;
    int socketDispatch = cortoPlazo.socketDispatch;
    free(arg);

    handshake* saludo = recibirHandshake(socketDispatch,ver);
    bool iniciarProceso = false;
    PCB pcbDeque;

    if (strcmp(protocoloReady, "SRT") == 0) {
        while(1){

            if(!iniciarProceso){
                sem_wait(&semaforoColaReady);
                sem_wait(&mutexReady);
                pcbDeque = colaReadyDequeue(colaReady);
                sem_post(&mutexReady);
            }

            cambioDeEstado(&pcbDeque,EXEC);
            

            MandarCPU mandarCPU = mandarACPUInterrupt(pcbDeque,socketDispatch,datosInterrupt); 

            if(strcmp(mandarCPU.motivo, "REPLANIFICAR") == 0){
                
                desalojoCPU(mandarCPU.pcb);
                cambioDeEstado(&mandarCPU.pcb, READY);

                sem_wait(&mutexReady);
                orderedInsertColaReady(colaReady, mandarCPU.pcb);
                sem_post(&mutexReady);
                sem_post(&semaforoColaReady);

                iniciarProceso = false;
            }
            else if(strcmp(mandarCPU.motivo, "EXIT") == 0){

                cambioDeEstado(&mandarCPU.pcb, EXIT);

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

                DUMP_MEMORY(&mandarCPU.pcb);

                iniciarProceso = false;
            }
        
        }
    }
    else if(strcmp(protocoloReady, "FIFO") == 0){
        while(1){

            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            PCB pcbDeque = colaReadyDequeue(colaReady);
            sem_post(&mutexReady);

            pcbDeque.estadoActual = EXEC;
            pcbDeque.ME[EXEC]++;

            MandarCPU mandarCPU = mandarACPU(pcbDeque,socketDispatch); 

            if(strcmp(mandarCPU.motivo, "EXIT") == 0){

                cambioDeEstado(&mandarCPU.pcb, EXIT);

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
                //Proceso init_proc = recibirParametrosINIT_PROC();
                //Ejecutar Crear nuevo proceso 
            }
            else if(strcmp(mandarCPU.motivo, "DUMP_MEMORY") == 0){

                syscallRecibida(mandarCPU.pcb, "DUMP_MEMORY");
                DUMP_MEMORY(&mandarCPU.pcb);
                //Ejecutar DUMP MEMORY 
            }
        }
        return NULL;
    }
    else if(strcmp(protocoloReady, "SJF") == 0){
        while(1){
            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            PCB pcbDeque = colaReadyDequeue(colaReady);
            sem_post(&mutexReady);

            cambioDeEstado(&pcbDeque, EXEC);

            MandarCPU mandarCPU = mandarACPU(pcbDeque,socketDispatch); 

            //Ejecuto segun los motivos que mande CPU
        }
    }
    return NULL;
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

MandarCPU mandarACPUInterrupt(PCB pcb,int socketDispatch, Interrupt* datosInterrupt){
    
    send(socketDispatch,&pcb.PID,sizeof(pcb.PID),0);
    send(socketDispatch,&pcb.PC,sizeof(pcb.PC),0);

    sem_wait(&mutexInterrupt);
    datosInterrupt->pcbEjecutandose = pcb;
    datosInterrupt->inProcess = true;
    sem_post(&mutexInterrupt);

    int recvPID;
    recv(socketDispatch,&recvPID,sizeof(pcb.PID),0);

    sem_wait(&mutexInterrupt);
    datosInterrupt->inProcess = false;
    sem_post(&mutexInterrupt);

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


void* hiloInterrupt(void* arg){

    ListaInterrupt* aInterrumpir = listaDeInterrupt;
    while(1){
        sem_wait(&mutexInterrupt);
        aInterrumpir = aInterrumpir->sig;
        if(aInterrumpir->datosInterrupt->inProcess){

            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            if(colaReady->primero->datoPCB.rafagaEstimada < aInterrumpir->datosInterrupt->pcbEjecutandose.rafagaEstimada){
                uint32_t mensajeInterrumpir = 100;
                send(aInterrumpir->datosInterrupt->socketInterrupt,&mensajeInterrumpir,sizeof(mensajeInterrumpir),0);
            }
            sem_post(&mutexReady);
            sem_post(&semaforoColaReady);
        }
        sem_post(&mutexInterrupt);
    }
}

void init_proc(Proceso* proceso){

    creacionDeProceso(*proceso);

    if(strcmp(protocoloNew, "FIFO") == 0){
        sem_wait(&mutexNew);
        orderedInsertColaNew(colaNew, proceso);
        sem_post(&mutexNew);
        sem_post(&semaforoColaNew);
    } else {
        sem_wait(&mutexRecienIngresados);
        orderedInsertColaNew(colaRecienIngresados, proceso);
        sem_post(&mutexRecienIngresados);
        sem_post(&semaforoColaRecienIngresados);
    }

    t_log* logger = log_create("kernel.log", "logInitProc", 1, LOG_LEVEL_INFO);
    log_info(logger, "Se crea el proceso %s con tamanio %ld", proceso->path, proceso->tamanio);
    log_destroy(logger);

}

//!--------------------------------------------------------------------------------------------------------------------------

void recibirParametrosIO(int socket){


}

Proceso* recibirParametrosINIT_PROC(int socket){
    
    Proceso* proceso = malloc(sizeof(Proceso));
    uint32_t largoPath;
    recv(socket,&largoPath,sizeof(uint32_t),0);
    void* buffer = malloc(largoPath + sizeof(int) + sizeof(long));
    recv(socket,buffer,largoPath + sizeof(int) + sizeof(long),0);
    proceso = deserializar_proceso(buffer);
    free(buffer);

    return proceso;

}

void DUMP_MEMORY(PCB* pcb){

    int conexionMemoria = crear_conexion(IPMemoria, puertoMemoria);
    int confirmacion = mandarHandshake("Kernel","Bidireccional",ver,conexionMemoria);

    cambioDeEstado(pcb, BLOCK);

    send(conexionMemoria,&pcb->PID,sizeof(int),0);
    
    //TODO poner en cola blocked
}