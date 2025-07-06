#include "medianoPlazo.h"

void* planificacionMedianoPlazo(void* arg){
    
    t_config* configKernel = (t_config*) arg;
    int tiempoSuspension = config_get_int_value(configKernel, "TIEMPO_SUSPENSION");

    while (1){

        sem_wait(&semaforoColaBlocked);

        sem_wait(&mutexBlocked);
        Proceso* proceso = colaBlockedDequeue(colaBlocked);
        sem_post(&mutexBlocked);

        unsleep(tiempoSuspension); // en milisegundos

        sem_wait(&mutexBlocked);
        bool sigueBloqueado = procesoSigueBloqueado(proceso);

        sem_post(&mutexBlocked);

        if(sigueBloqueado){
            log_info(logger, "El proceso %d sigue bloqueado, se lo transiciona a SUSPENDED_BLOCKED", proceso->PID);

            // se lo mueve a susp Blocked

            sem_wait (&mutexSuspBlocked);
            colaSuspBlockedEnqueue(colaSuspBlocked, proceso);
            sem_post(&mutexSuspBlocked);
            // y se informa a memoria que debe ser movido de princi a swap
            informarMemoriaSuspension(proceso);

            // como se libera espacio.. chequeo NEW y SUSP.READY
            verificarEspacioEnMemoria();// TODO
        }
    }   

    return NULL;
}
    




