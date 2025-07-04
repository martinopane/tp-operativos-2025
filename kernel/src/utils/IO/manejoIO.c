#include "manejoIO.h"
#define ver "v1.0"

void *atenderIO(void *arg){
    while (1){
        nodoIO* argumentos = (nodoIO*) arg;

        sem_wait(&(argumentos->semaforoPeticiones));
        sem_wait(&(argumentos->mutex));

        argumentos->peticionActual = queue_pop(argumentos->peticiones);
        
        sem_post(&(argumentos->mutex));
        
        send(argumentos->socketCLiente,&(argumentos->peticionActual->tiempo_uso_IO),sizeof(uint32_t),0);
        send(argumentos->socketCLiente,&(argumentos->peticionActual->pcb->PID),sizeof(int),0);
        int flag; 

        int tamanioRecv = recv(argumentos->socketCLiente,&flag,sizeof(flag),0);
        if ((tamanioRecv>0) && (flag==1))
        {
            //TODO esperar mediano plazo, ya que es el handeler de los estados (susp/blocked/..)
        }
        else{
            sem_wait(&(argumentos->mutex));

            cambioDeEstado(argumentos->peticionActual->pcb,EXIT);

            sem_wait(&mutexExit);   

            colaExitEnqueue(colaExit,argumentos->peticionActual->pcb);
            argumentos->peticionActual->pcb = NULL;

            sem_post(&mutexExit); 
            
            sem_post(&semaforoColaExit);
            sem_post(&(argumentos->mutex));
        }

    }
}

