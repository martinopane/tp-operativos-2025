#include "medianoPlazo.h"

void* planificacionMedianoPlazo(void* arg){
    
    t_config* configKernel = (t_config*) arg;
    int tiempoSuspension = config_get_int_value(configKernel, "TIEMPO_SUSPENSION");
    
    while (1){
        
        if(list_is_empty(listaBlocked)){
            pthread_mutex_lock(&elementosEnBlocked);
        }

        int i = 0;
        while(i<list_size(listaBlocked)){
            sem_wait(&mutexBlocked);
            NodoMedianoPlazo* nodoMedianoPlazo= list_get (listaBlocked, i);
            sem_wait(&nodoMedianoPlazo->mutexBlocked);
            sem_post(&mutexBlocked);

            if(nodoMedianoPlazo->pcb != NULL && nodoMedianoPlazo->pcb->estadoActual == BLOCK && temporal_gettime(nodoMedianoPlazo->tiempoBlocked)> tiempoSuspension){
                cambioDeEstado(nodoMedianoPlazo->pcb, SUSP_BLOCKED);
                informarMemoriaSuspension(nodoMedianoPlazo->pcb);

                sem_wait(&mutexBlocked);
                list_remove(listaBlocked, i);
                sem_post(&mutexBlocked);

                temporal_destroy(nodoMedianoPlazo->tiempoBlocked);
                free(nodoMedianoPlazo);
            }else{
                sem_post(&nodoMedianoPlazo->mutexBlocked);
                i++;
            }
        }
    }

}
    




