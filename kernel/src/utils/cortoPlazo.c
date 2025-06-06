#include "main.h"
#define ver "v1.0"

void* planificaionCortoPlazo(void* arg){
    CortoPlazo  cortoPlazo = *( CortoPlazo*) arg;
    char* protocolo = cortoPlazo.protocolo;
    int socketInterrupt = cortoPlazo.socketInterrupt;
    int socketDispatch = cortoPlazo.socketDispatch;
    free(arg);

    handshake* saludo = recibirHandshake(socketDispatch,ver);

    if (strcmp(protocolo, "SRT") == 0) {
        while(1){

        }
    }
    else if(strcmp(protocolo, "FIFO") == 0 || strcmp(protocolo, "SJF") == 0){
        while(1){

            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            PCB pcbDeque = colaReadyDequeue(colaReady);
            sem_post(&mutexReady);

            pcbDeque.estadoActual = EXEC;
            pcbDeque.MT[EXEC]++;

            MandarCPU mandarCPU = mandarACPU(pcbDeque,socketDispatch); 

            if(strcmp(mandarCPU.motivo, "EXIT") == 0){

                mandarCPU.pcb.MT[EXIT]++;
                mandarCPU.pcb.estadoActual = EXIT;

                sem_wait(&mutexExit);
                colaExitEnqueue(colaExit,mandarCPU.pcb);
                sem_post(&mutexExit);
                sem_post(&semaforoColaExit);
            }
            else if(strcmp(mandarCPU.motivo, "IO") == 0){
                recibirParametrosIO();
                //Ejecutar IO
            }
            else if(strcmp(mandarCPU.motivo, "INIT_PROC") == 0){
                Proceso init_proc = recibirParametrosINIT_PROC();
                //Ejecutar Crear nuevo proceso 
            }
            else if(strcmp(mandarCPU.motivo, "DUMP_MEMORY") == 0){
                //Ejecutar DUMP MEMORY 
            }
        }
    }
    else if(strcmp(protocolo, "SJF") == 0){
        while(1){
            sem_wait(&semaforoColaReady);
            sem_wait(&mutexReady);
            PCB pcbDeque = colaReadyDequeue(colaReady);
            sem_post(&mutexReady);

            pcbDeque.estadoActual = EXEC;
            pcbDeque.MT[EXEC]++;

            MandarCPU mandarCPU = mandarACPU(pcbDeque,socketDispatch); 

            //Ejecuto segun los motivos que mande CPU
        }
    }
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