#include "manejoIO.h"
#define ver "v1.0"

void *atenderIO(void *arg)
{

    bool flagMurio = false;
    datosIO *datos = (datosIO *)arg;
    nodoIO* argumentos = datos->nodo;
    t_log *loggerIO = log_create("KernelIO.log","KernelIO" ,1,LOG_LEVEL_INFO);
    while (1)
    {

        sem_wait(&(argumentos->semaforoPeticiones));
        sem_wait(&(argumentos->mutex));

        t_info_IO* peticionActual = queue_pop(argumentos->peticiones);

        sem_post(&(argumentos->mutex));
        
        signal(SIGPIPE, SIG_IGN);
        if((send(datos->socket, &(peticionActual->pcb->PID), sizeof(int), 0)) <=0 || (send(datos->socket, &(peticionActual->tiempo_uso_IO), sizeof(uint32_t), 0)) <=0){
            log_error(loggerIO,"Se cerro conexion");

           muerteIO(argumentos,loggerIO, peticionActual);

            return NULL;
        }
    
        int flag;

        log_info(loggerIO, "## (%d) - Bloqueado por IO: %s", peticionActual->pcb->PID, argumentos->nombreDispositivo);


        int tamanioRecv = recv(datos->socket, &flag, sizeof(flag), 0);
        if ((tamanioRecv > 0) && (flag == 1))
        {   
            
            if(peticionActual->pcb->estadoActual==SUSP_BLOCKED){
                cambioDeEstado(peticionActual->pcb,SUSP_READY);
                queue_push(colaSuspReady,peticionActual->pcb);
                sem_post(&semaforoSuspReady);
                sem_post(&esperandoLargoPlazo);
            }
            else if (peticionActual->pcb->estadoActual==BLOCK)
            {
                cambioDeEstado(peticionActual->pcb,READY);

                if(strcmp(protocoloReady, "FIFO") == 0)
                {
                    colaReadyEnqueue(colaReady,peticionActual->pcb);
                    sem_post(&semaforoColaReady);
                }

                else{
                    orderedInsertColaReady(colaReady,peticionActual->pcb);
                    sem_post(&semaforoColaReady);
                    sem_post(&esperandoLargoPlazo);
                    }
                sem_post(&esperaInterrupt);
            }  
        }
        else
        {
            muerteIO(argumentos, loggerIO, peticionActual);
            return NULL;
        }
    }
}

void muerteIO(nodoIO* argumentos, t_log* loggerIO, t_info_IO* peticionActual){

     if(argumentos->cantidadIOs == 1){ //Si ya no hay IO con ese nombre
                dictionary_remove (dispositivoIO, argumentos->nombreDispositivo);
                sem_wait(&(argumentos->mutex));
                cambioDeEstado(peticionActual->pcb, EXIT);
                sem_wait(&mutexExit);
                colaExitEnqueue(colaExit, peticionActual->pcb); 
                sem_post(&semaforoColaExit);
            
                log_error(loggerIO,"Se cerro conexion10");

                while(!queue_is_empty(argumentos->peticiones))
                {
                    argumentos->peticionActual = queue_pop(argumentos->peticiones);
                    cambioDeEstado(peticionActual->pcb, EXIT);
                    colaExitEnqueue(colaExit, peticionActual->pcb);
                    sem_post(&semaforoColaExit);
                }
                log_error(loggerIO,"Se cerro conexion20");
                sem_post(&mutexExit);
                sem_post(&(argumentos->mutex));
            }
            else{ //SI hay mas, solo va a exit el que uso ahora
                argumentos->cantidadIOs--;
                sem_wait(&(argumentos->mutex));

                cambioDeEstado(peticionActual->pcb, EXIT);

                sem_wait(&mutexExit);

                colaExitEnqueue(colaExit, peticionActual->pcb);
                peticionActual->pcb = NULL;

                sem_post(&mutexExit);

                sem_post(&semaforoColaExit);
                sem_post(&(argumentos->mutex));

            }
}