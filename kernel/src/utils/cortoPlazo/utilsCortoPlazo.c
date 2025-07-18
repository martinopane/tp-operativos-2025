#include "cortoPlazo.h"

MandarCPU mandarACPU(PCB* pcb,int socketDispatch){
    
    send(socketDispatch,&pcb->PID,sizeof(pcb->PID),0);
    send(socketDispatch,&pcb->PC,sizeof(pcb->PC),0);

    char buffer[28];
    int cantBytes = recv(socketDispatch, buffer, sizeof(buffer), 0);

    if (cantBytes <= 0) {
        perror("Error en recv");
        exit(1);
    }

    int offset = 0;
    int recvPID;
    memcpy(&recvPID, buffer + offset, sizeof(int));
    offset += sizeof(int);

    int recvPC;
    memcpy(&recvPC, buffer + offset, sizeof(int));
    offset += sizeof(int);

    char* motivo = malloc(20 * sizeof(char));
    memcpy(motivo, buffer + offset, 20);

    if(pcb->PID != recvPID)
    {

        t_log* logger = log_create("kernel.log","logErrorCPU",1,LOG_LEVEL_ERROR);
        log_error(logger,"Los PID no coinciden");
        log_destroy(logger);
        close(socketDispatch);
        abort();
    }
    
    pcb->PC=recvPC;

    MandarCPU mandarACpu;
    strcpy(mandarACpu.motivo,motivo);
    mandarACpu.pcb=pcb;

    return mandarACpu;
}

MandarCPU mandarACPUInterrupt(PCB* pcb,int socketDispatch, Interrupt* datosInterrupt){
    
    send(socketDispatch,&pcb->PID,sizeof(int),0);
    send(socketDispatch,&pcb->PC,sizeof(int),0);

    sem_wait(&mutexInterrupt);
    datosInterrupt->pcbEjecutandose = pcb;
    datosInterrupt->inProcess = true;
    sem_post(&esperaInterrupt);//Si ocurre algo, recien ahi 
    sem_post(&mutexInterrupt);

    int recvPID;
    recv(socketDispatch,&recvPID,sizeof(int),0);

    sem_wait(&mutexInterrupt);
    datosInterrupt->inProcess = false;
    sem_post(&mutexInterrupt);

    int recvPC;
    recv(socketDispatch,&recvPC,sizeof(int),0);

    char motivo[20];
    recv(socketDispatch,motivo,sizeof(char[20]),0);

    if(pcb->PID != recvPID)
    {
        t_log* logger = log_create("kernel.log","logErrorCPU",1,LOG_LEVEL_ERROR);
        log_error(logger,"Los PID no coinciden");
        log_destroy(logger);
        close(socketDispatch);
        abort();
    }
    
    pcb->PC=recvPC;

    MandarCPU mandarCpu;
    strcpy(mandarCpu.motivo,motivo);
    mandarCpu.pcb=pcb;

    return mandarCpu;
}

void init_proc(Proceso* proceso){

    const char* prefijo = "src/revenge-of-the-cth-pruebas/";
    char* path_original = strdup(proceso->path);  // Copia segura
    asprintf(&proceso->path, "%s%s", prefijo, path_original);


    proceso->PID = contadorPID;
    contadorPID++;
    if(strcmp(protocoloNew, "FIFO") == 0){
        sem_wait(&mutexNew);
        colaNewEnqueue(colaNew, proceso);
        sem_post(&mutexNew);
        sem_post(&semaforoColaNew);
    } else {
        sem_wait(&mutexRecienIngresados);
        orderedInsertColaNew(colaRecienIngresados, proceso);
        sem_post(&mutexRecienIngresados);
        sem_post(&semaforoColaRecienIngresados);
    }
    creacionDeProceso(*proceso);
    sem_post(&esperandoLargoPlazo);
   
    t_log* logger = log_create("kernel.log", "logInitProc", 1, LOG_LEVEL_INFO);
    log_info(logger, "Se crea el proceso %s con tamanio %ld", proceso->path, proceso->tamanio);
    log_destroy(logger);

}

Proceso* recibirParametrosINIT_PROC(int socket){
    uint32_t size;
    if (recv(socket, &size, sizeof(uint32_t), 0) <= 0) {
        close(socket);
        return NULL;
    }

    void* buffer = malloc(size + sizeof(int) + sizeof(long));
    if (recv(socket, buffer, size + sizeof(int) + sizeof(long), 0) <= 0) {  
        free(buffer);
        close(socket);
        return NULL;
    }

    Proceso* p = deserializar_proceso(buffer, size);
    free(buffer);

    return p;
}

datosSyscallIO recibirParametrosIO(int socket, PCB* pcb){
    uint32_t tamanioNombreIO;
    recv(socket,&tamanioNombreIO,sizeof(uint32_t),0);
    datosSyscallIO datosIO;
    datosIO.peticion = malloc(sizeof(t_info_IO));
    recv(socket,&(datosIO.nombreIO),tamanioNombreIO,0);
    recv(socket,&(datosIO.peticion->tiempo_uso_IO),sizeof(uint32_t),0);
    datosIO.peticion->pcb = pcb;

    return datosIO;
}

void DUMP_MEMORY(PCB* pcb) {
    int conexionMemoria = crear_conexion(IPMemoria, puertoMemoria);
    int confirmacion = mandarHandshake("KERNEL", "Dump_Memory", ver, conexionMemoria);
    t_log* logger = log_create("kernel.log", "logDumpMemory", 1, LOG_LEVEL_INFO);
    if (confirmacion != 1) {
        log_error(logger, "Fallo el handshake con Memoria para DUMP_MEMORY");
        close(conexionMemoria);
        return;
    }

    // Enviar el PID del proceso
    send(conexionMemoria, &pcb->PID, sizeof(int), 0);

    cambioDeEstado(pcb, BLOCK);

    //Hilo mediano plazo
    pthread_t hiloMedianoPlazo;
    pthread_create(&hiloMedianoPlazo,NULL,planificacionMedianoPlazo,pcb);
    pthread_detach(hiloMedianoPlazo);

    // Esperar confirmación "OK"
    bool respuesta = false;
    if(recv(conexionMemoria, &respuesta,sizeof(bool), 0) <= 0){
        log_warning(logger, "confirmacion mal recibida");
        abort();
    }
    else if(!respuesta){
        log_warning(logger, "fallo al hacer dump memory");
        abort();
    }
    log_info(logger, "dump memory realizado");
    log_destroy(logger);
    //free(respuesta);
    close(conexionMemoria);

    if(pcb->estadoActual==SUSP_BLOCKED){
            cambioDeEstado(pcb,SUSP_READY);
            queue_push(colaSuspReady,pcb);
            sem_post(&semaforoSuspReady);
            sem_post(&esperandoLargoPlazo);
        }
        else if (pcb->estadoActual==BLOCK)
        {
            cambioDeEstado(pcb,READY);

            if(strcmp(protocoloReady, "FIFO") == 0)
            {
                colaReadyEnqueue(colaReady,pcb);
                sem_post(&semaforoColaReady);
            }
            else{
                orderedInsertColaReady(colaReady,pcb);
                sem_post(&semaforoColaReady);
                sem_post(&esperandoLargoPlazo);
                } 
            sem_post(&esperaInterrupt);
        }  

}

//interrupcion IO
void INTERRUPCION_IO(datosSyscallIO datos){
    nodoIO *nodo=dictionary_get(dispositivoIO,datos.nombreIO);

    if(nodo==NULL){
        cambioDeEstado(datos.peticion->pcb, EXIT); 

        sem_wait(&mutexExit);

        colaExitEnqueue(colaExit,datos.peticion->pcb);

        sem_post(&mutexExit);

        sem_post(&semaforoColaExit);
    }
    else{
        cambioDeEstado(datos.peticion->pcb,BLOCK);

        pthread_t hiloMedianoPlazo;
        pthread_create(&hiloMedianoPlazo,NULL,planificacionMedianoPlazo,datos.peticion->pcb);
        pthread_detach(hiloMedianoPlazo);

        sem_wait(&(nodo->mutex));
        queue_push(nodo->peticiones,datos.peticion);
        sem_post(&(nodo->semaforoPeticiones));
        sem_post(&(nodo->mutex));
    }
}   

void calculoEstimadoRafaga(PCB* pcb){

    pcb->rafagaEstimada = pcb-> rafagaEstimada * alfaRafaga + (1 - alfaRafaga) * temporal_gettime (pcb->tiempoEjecucionCPU);

    temporal_destroy (pcb->tiempoEjecucionCPU);

    pcb->tiempoEjecucionCPU = temporal_create();
    temporal_stop(pcb->tiempoEjecucionCPU);
}