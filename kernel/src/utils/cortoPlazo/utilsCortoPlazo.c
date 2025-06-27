#include "cortoPlazo.h"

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

void recibirParametrosIO(int socket){


}

Proceso* recibirParametrosINIT_PROC(int socket){
    
    Proceso* proceso = malloc(sizeof(Proceso));

    recivir_proceso(socket, proceso);

    return proceso;

}

void DUMP_MEMORY(PCB* pcb){

    int conexionMemoria = crear_conexion(IPMemoria, puertoMemoria);
    int confirmacion = mandarHandshake("Kernel","Bidireccional",ver,conexionMemoria);

    cambioDeEstado(pcb, BLOCK);

    send(conexionMemoria,&pcb->PID,sizeof(int),0);
    
    //TODO poner en cola blocked
}