#include "main.h"
#define ver "v1.0"

void* atenderIO(void* arg){
    while (1){
        nodoIO* argumentos = (nodoIO*) arg;

        sem_wait(&(argumentos->semaforoPeticiones));
        sem_wait(&(argumentos->mutex));

        t_info_IO *peticiones = queue_pop(argumentos->peticiones);
        
        sem_post(&(argumentos->mutex));

        // send(argumentos->socketCLiente,peticiones->tiempo_uso_IO,sizeof(uint32_t),0);
        // send(argumentos->socketCLiente,peticiones->pcb.PID,sizeof(int),0);
        //! corregir sends
        int flag; //!! yo (santi) lo puse para poder testear otras cosas, sino no compila

        int tamanioRecv = recv(argumentos->socketCLiente,&flag,sizeof(flag),0);
        if (tamanioRecv>0)
        {
            //TODO esperar mediano plazo, ya que es el handeler de los estados (susp/blocked/..)
        }
        else{
            sem_wait(&(argumentos->mutex));

            cambioDeEstado(&peticiones->pcb,EXIT);

            sem_wait(&mutexExit);



            sem_post(&(argumentos->mutex));
        }

    }
}

