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

    printf("Motivo recibido: %s\n", motivo); fflush(stdout);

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
    
        printf("El estado actual antes de cambiar: "); fflush(stdout);
    printf(nombre_estado(pcb->estadoActual));fflush(stdout);

    return mandarACpu;
}

MandarCPU mandarACPUInterrupt(PCB* pcb,int socketDispatch, Interrupt* datosInterrupt){
    
    send(socketDispatch,&pcb->PID,sizeof(int),0);
    send(socketDispatch,&pcb->PC,sizeof(int),0);

    sem_wait(&mutexInterrupt);
    datosInterrupt->pcbEjecutandose = pcb;
    datosInterrupt->inProcess = true;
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

    const char* prefijo = "/home/utnso/revenge-of-the-cth-pruebas/";
    char* path_original = strdup(proceso->path);  // Copia segura
    asprintf(&proceso->path, "%s%s", prefijo, path_original);


    proceso->PID = contadorPID;
    contadorPID++;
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
   
    //printf("el pid del proceso es: %s\n" ,proceso->PID);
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
    printf("el tamanio es: %d\n" , size);

    void* buffer = malloc(size + sizeof(int) + sizeof(long));
    if (recv(socket, buffer, size + sizeof(int) + sizeof(long), 0) <= 0) {  
        free(buffer);
        close(socket);
        return NULL;
    }

    Proceso* p = deserializar_proceso(buffer, size);
    free(buffer);

    //printf("el path del proceso es: %s\n", p->path);
    return p;
}

datosSyscallIO recibirParametrosIO(int socket, PCB* pcb){
    uint32_t tamanioNombreIO;
    recv(socket,&tamanioNombreIO,sizeof(uint32_t),0);
    datosSyscallIO datosIO;
    datosIO.peticion = malloc(sizeof(t_info_IO));
    recv(socket,&(datosIO.nombreIO),tamanioNombreIO,0);
    printf(datosIO.nombreIO);fflush(stdout);
    recv(socket,&(datosIO.peticion->tiempo_uso_IO),sizeof(uint32_t),0);
    datosIO.peticion->pcb = pcb;

    return datosIO;
}

void DUMP_MEMORY(PCB* pcb) {
    int conexionMemoria = crear_conexion(IPMemoria, puertoMemoria);
    int confirmacion = mandarHandshake("Kernel", "Dump_Memory", ver, conexionMemoria);
    t_log* logger = log_create("kernel.log", "logDumpMemory", 1, LOG_LEVEL_INFO);
    if (confirmacion != 1) {
        log_error(logger, "Fallo el handshake con Memoria para DUMP_MEMORY");
        close(conexionMemoria);
        return;
    }

    // Enviar el PID del proceso
    send(conexionMemoria, &pcb->PID, sizeof(int), 0);
    cambioDeEstado(pcb, BLOCK);
    // Esperar confirmación "OK"
    uint32_t len_ok;
    if (recv(conexionMemoria, &len_ok, sizeof(uint32_t), 0) <= 0) {
        log_error(logger, "Error al recibir tamaño de respuesta de Memoria (DUMP_MEMORY)");
        close(conexionMemoria);
        return;
    }

    char* respuesta = malloc(len_ok);
    if (recv(conexionMemoria, respuesta, len_ok, 0) <= 0) {
        log_error(logger, "Error al recibir respuesta de Memoria (DUMP_MEMORY)");
        free(respuesta);
        close(conexionMemoria);
        return;
    }

    if (strcmp(respuesta, "OK") == 0) {
        log_info(logger, "Memoria confirmó dump exitoso para PID %d", pcb->PID);
    } else {
        log_warning(logger, "Respuesta inesperada de Memoria en DUMP_MEMORY: %s", respuesta);
    }

    free(respuesta);
    close(conexionMemoria);

    NodoMedianoPlazo *nodoMP = malloc(sizeof(NodoMedianoPlazo));
    nodoMP->pcb = pcb;
    sem_init(&(nodoMP->mutexBlocked), 0, 1);
    nodoMP->tiempoBlocked = temporal_create();
        
    sem_wait(&mutexBlocked);
    list_add(listaBlocked, nodoMP);
    sem_post(&mutexBlocked);
    pthread_mutex_unlock(&elementosEnBlocked);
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

        NodoMedianoPlazo *nodoMP=malloc(sizeof(NodoMedianoPlazo));
        nodoMP->pcb=datos.peticion->pcb;

        sem_init(&(nodoMP->mutexBlocked),0,1);
        nodoMP->tiempoBlocked=temporal_create();
        
        sem_wait(&mutexBlocked);
        list_add(listaBlocked,nodoMP);
        sem_post(&mutexBlocked);
        pthread_mutex_unlock(&elementosEnBlocked);
        datos.peticion->nodoMP=nodoMP;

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