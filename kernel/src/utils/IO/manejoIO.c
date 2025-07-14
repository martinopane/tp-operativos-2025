#include "manejoIO.h"
#define ver "v1.0"

void *atenderIO(void *arg)
{

    nodoIO *argumentos = (nodoIO *)arg;
    t_log *loggerIO = log_create("KernelIO.log","KernelIO" ,1,LOG_LEVEL_INFO);
    while (1)
    {

        sem_wait(&(argumentos->semaforoPeticiones));
        sem_wait(&(argumentos->mutex));

        argumentos->peticionActual = queue_pop(argumentos->peticiones);

        sem_post(&(argumentos->mutex));
        
        signal(SIGPIPE, SIG_IGN);
        if((send(argumentos->socketCLiente, &(argumentos->peticionActual->pcb->PID), sizeof(int), 0)) <=0 || (send(argumentos->socketCLiente, &(argumentos->peticionActual->tiempo_uso_IO), sizeof(uint32_t), 0)) <=0){
            log_error(loggerIO,"Se cerro conexion");

            dictionary_remove (dispositivoIO, argumentos->nombreDispositivo);
            sem_wait(&(argumentos->mutex));
            cambioDeEstado(argumentos->peticionActual->pcb, EXIT);
            sem_wait(&mutexExit);
            colaExitEnqueue(colaExit, argumentos->peticionActual->pcb); 
            sem_post(&semaforoColaExit);
        
            log_error(loggerIO,"Se cerro conexion10");

            while(!queue_is_empty(argumentos->peticiones))
            {
                argumentos->peticionActual = queue_pop(argumentos->peticiones);
                cambioDeEstado(argumentos->peticionActual->pcb, EXIT);
                colaExitEnqueue(colaExit, argumentos->peticionActual->pcb);
                sem_post(&semaforoColaExit);
            }
            log_error(loggerIO,"Se cerro conexion20");
            argumentos->peticionActual->pcb = NULL;
            sem_post(&mutexExit);
            sem_post(&(argumentos->mutex));

            return NULL;
        }
    
        int flag;

        log_info(loggerIO, "## (%d) - Bloqueado por IO: %s", argumentos->peticionActual->pcb->PID, argumentos->nombreDispositivo);


        int tamanioRecv = recv(argumentos->socketCLiente, &flag, sizeof(flag), 0);
        if ((tamanioRecv > 0) && (flag == 1))
        {   
            sem_wait(&(argumentos->peticionActual->nodoMP->mutexBlocked));
            if(argumentos->peticionActual->pcb->estadoActual==SUSP_BLOCKED){
                cambioDeEstado(argumentos->peticionActual->pcb,SUSP_READY);
                queue_push(colaSuspReady,argumentos->peticionActual->pcb);
                sem_post(&semaforoSuspReady);
                sem_post(&esperandoLargoPlazo);
            }
            else if (argumentos->peticionActual->pcb->estadoActual==BLOCK)
            {
                cambioDeEstado(argumentos->peticionActual->pcb,READY);

                if(strcmp(protocoloReady, "FIFO") == 0)
                {
                    colaReadyEnqueue(colaReady,argumentos->peticionActual->pcb);
                    sem_post(&semaforoColaReady);
                }
                else{
                    orderedInsertColaReady(colaReady,argumentos->peticionActual->pcb);
                    sem_post(&semaforoColaReady);
                    } 
            }
            sem_post(&(argumentos->peticionActual->nodoMP->mutexBlocked));  
        }
        else
        {
            sem_wait(&(argumentos->mutex));

            cambioDeEstado(argumentos->peticionActual->pcb, EXIT);

            sem_wait(&mutexExit);

            colaExitEnqueue(colaExit, argumentos->peticionActual->pcb);
            argumentos->peticionActual->pcb = NULL;

            sem_post(&mutexExit);

            sem_post(&semaforoColaExit);
            sem_post(&(argumentos->mutex));
        }
    }
}