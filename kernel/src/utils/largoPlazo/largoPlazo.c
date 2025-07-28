#include "largoPlazo.h"

void* planificacionLargoPlazoMemoria(void* arg){
    t_log* loggerWarning = log_create("kernel.log","logwarnign",1,LOG_LEVEL_WARNING);

    void (*estrategiaDeEncolado)(ColaReady*, PCB*);
    if(strcmp(protocoloReady, "FIFO") == 0){
        estrategiaDeEncolado = colaReadyEnqueue;
    }
    else{
        estrategiaDeEncolado = orderedInsertColaReady;
    }

    if (strcmp(protocoloNew, "FIFO") == 0){
        free(arg);

        while(1){
            sem_wait(&esperandoLargoPlazo);
            sem_wait(&semaforoSeLiberoMemoria);

            sem_wait(&mutexSuspReady);
            if(!queue_is_empty(colaSuspReady)){
                sem_post(&mutexSuspReady);
                
                largoPlazoSuspReady(estrategiaDeEncolado);

                sem_wait(&mutexSuspReady);
            }
            else if(queue_is_empty(colaSuspReady)){

                sem_post(&mutexSuspReady);

                largoPlazoFIFO(estrategiaDeEncolado);
                sem_wait(&mutexSuspReady);
            }
            sem_post(&mutexSuspReady);
        }
    }
    else if (strcmp(protocoloNew, "PMCP") == 0){

        while(1){
            
            sem_wait(&esperandoLargoPlazo); //Si hay alguno esperando, veo en cual
            log_warning(loggerWarning, "empieza a ver");
            sem_wait(&mutexSuspReady);
            log_warning(loggerWarning, "mutex susp");
            sem_wait(&mutexRecienIngresados);
            log_warning(loggerWarning, "mtex recien ingresados");
            if(queue_is_empty(colaSuspReady) && colaRecienIngresados->primero != NULL){ //Cola tier 1
            log_warning(loggerWarning, "entra a recien ingresados");
                sem_post(&mutexSuspReady);
                sem_post(&mutexRecienIngresados);
                recienIngresados(NULL);
            }
            else{
                sem_post(&mutexSuspReady);
                sem_post(&mutexRecienIngresados);

                sem_wait(&semaforoSeLiberoMemoria);

                sem_wait(&mutexSuspReady);
                if(!queue_is_empty(colaSuspReady)){ //Cola prioeridad 0
                log_warning(loggerWarning, "entra a susp");

                    sem_post(&mutexSuspReady);

                    largoPlazoSuspReady(estrategiaDeEncolado);
                }
                else if(colaNew->primero != NULL){ //Cola prioridad 2
                log_warning(loggerWarning, "entra a normal");
                
                    sem_post(&mutexSuspReady);

                    largoPlazoPMCP(estrategiaDeEncolado);
                }
                else{
                    sem_post(&mutexSuspReady);
                }
            }
        }
    }
    else{
        t_log* logger = log_create("kernel.log","logErrorLargoPLazo",1,LOG_LEVEL_ERROR);
        log_error(logger,"Error en la planificacion de la cola NEW, protocolo invalido");
        log_destroy(logger);
        abort();
    }

}

int preguntarEspacioMemoria(Proceso* proceso,char* IP, char* PUERTO, char* conectionType){ 

    int socketMemoria = crear_conexion(IP,PUERTO);
    int confirmacion = mandarHandshake("KERNEL",conectionType,ver,socketMemoria);
    int buffer=0;

    if(confirmacion != 1){
        t_log* logger = log_create("kernel.log","logErrorHandshake",1,LOG_LEVEL_ERROR);
        log_error(logger,"Algo malio sal al intentar liberar el PCB");
        log_destroy(logger);
        close(socketMemoria);
        buffer = 0;
    }
    else{
        uint32_t bytes = 0;
        void* aMandar = serializar_proceso(proceso,&bytes);
        send(socketMemoria,aMandar,bytes,0);
        free(aMandar);

        recv(socketMemoria, &buffer, sizeof(bool), 0);
        close(socketMemoria);
    }

    return buffer;
}

//!================================================================================================================

void* planificacionLargoPlazoLiberar(void* arg){

    t_log* logger = log_create("kernel.log","loggerExit",1,logLevel);

    while(1){
        sem_wait(&semaforoColaExit);
        sem_wait(&mutexExit);
        PCB* pcb = colaExitDequeue(colaExit);
        sem_post(&mutexExit);
        
        mandarPCBALiberar(IPMemoria,puertoMemoria,pcb->PID);

        mostrarMetricasDeEstado(logger,pcb);
        finDeProceso(pcb);

        sem_post(&semaforoSeLiberoMemoria);
    }

    log_destroy(logger);
}

void mandarPCBALiberar(char* IP, char* PUERTO,int PID){

    int socket = crear_conexion(IP,PUERTO);
    int respuesta = mandarHandshake("KERNEL","Emisor", ver,socket);
    if(respuesta != 1){
        t_log* logger = log_create("kernel.log","logErrorHandshake",1,LOG_LEVEL_ERROR);
        log_error(logger,"Algo malio sal al intentar liberar el PCB");
        log_destroy(logger);
        close(socket);
    }
    else{

        send(socket,&PID,sizeof(int),0);
        bool confirmacion;
        recv(socket, &confirmacion, sizeof(bool), 0);
        if (!confirmacion){
            abort();
        }
        close(socket);
    }

}