#include "main.h"

hilo_servidor* inicializar_hilo_servidor(char* puerto,t_log* log){
    hilo_servidor* kernelHilo = malloc(sizeof(hilo_servidor));
    kernelHilo->PUERTO = puerto;
    kernelHilo->logger = log;
    return kernelHilo;
}

void* funcion_servidor(void* arg){

    //Saco la info de la struct
        hilo_servidor hiloServidor = *(hilo_servidor*) arg;
        t_log* log = hiloServidor.logger;
        char* puerto = hiloServidor.PUERTO;
        free(arg);

    //Lo mismo que estaba antes, solo qie en una funcion
        int kernel_fd = iniciar_servidor(puerto,log);
        log_info(log, "Kernel listo para recibir al cliente");
        
        while (1) {
            int cliente_fd = esperar_cliente(kernel_fd,log); 

            if (cliente_fd == -1) {
                continue; 
            }

            datos_atender_cliente* cliente = malloc(sizeof(datos_atender_cliente));
            cliente->cliente_fd = cliente_fd;
            cliente->logger = log;
            cliente->version = ver;

            pthread_t threadServidor;
            pthread_create(&threadServidor, NULL, atender_cliente, cliente);
            pthread_detach(threadServidor);
        }

}

void *conectar_kernel_memoria(void *arg){

    int conexionMemoria;
    char* ipMemoria;
    char* puertoMemoria;
       //TODO: char* valorMemoria;

    ipMemoria = config_get_string_value(arg, "IP_MEMORIA");
    puertoMemoria = config_get_string_value(arg, "PUERTO_MEMORIA");
        //TODO: valorMemoria = config_get_string_value(arg, "CLAVE");

    conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);

    //paquete(conexionMemoria);
    int confirmacion = mandarHandshake("KERNEL","bidireccional",ver,conexionMemoria);
    switch (confirmacion) {
        case 1:
            printf("Conexion exitosa!!!\n");
            break;
        case 0:
            printf("Esta mal el header\n");
            break;
        case -1:
            printf("Versiones incompatibles\n");
            break;
        default:
            printf("Error exception: Error desconocido a la hora de mandar el handshake\n");
            break;
    }

    liberar_conexion(conexionMemoria);

    return NULL;
}

void* planificacionLargoPlazoMemoria(void* arg){
    ProcesoReady  procesoReady = *( ProcesoReady*) arg;
    int memoria_fd = procesoReady.cliente_fd;
    char* protocolo = procesoReady.tipoDeProtocolo;
    free(arg);
    
    while(1){
        sem_wait(&semaforoColaNew);
        SubColaNew* procesoActual = colaNewDequeue(colaNew);

        PCB pcbActual = procesoActual->datoPCB;

        pcbActual.PC = preguntarEspacioMemoria(procesoActual->proceso,memoria_fd);

        if (strcmp(protocolo, "FIFO") == 0) {
            while(pcbActual.PC == NULL){
                sem_wait(&semaforoSeLiberoMemoria);
                pcbActual.PC = preguntarEspacioMemoria(procesoActual->proceso, memoria_fd);
            }
        } 
        else if (strcmp(protocolo, "PMCP") == 0) {
            while(pcbActual.PC == NULL){
                orderedInsertColaNew(colaNew, procesoActual);
                sem_wait(&semaforoSeLiberoMemoria);
                procesoActual = colaNewDequeue(colaNew);
                pcbActual = procesoActual->datoPCB;
                pcbActual.PC = preguntarEspacioMemoria(procesoActual->proceso, memoria_fd);
            }
        }

        colaReadyEnqueue(colaReady, pcbActual);
        free(procesoActual);
    }
}