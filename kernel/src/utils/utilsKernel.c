#include "main.h"
#define ver "v1.0"

ColaNew* colaRecienIngresados = NULL; 
sem_t semaforoColaRecienIngresados;
sem_t mutexRecienIngresados;

ColaNew* colaNew = NULL;  
sem_t semaforoColaNew;
sem_t mutexNew;

ColaReady* colaReady = NULL;    
sem_t semaforoColaReady;
sem_t mutexReady;

ColaExit* colaExit = NULL;
sem_t semaforoColaExit;
sem_t mutexExit;

sem_t semaforoSeLiberoMemoria;

ListaInterrupt* listaDeInterrupt = NULL;
sem_t mutexInterrupt;

char* protocoloNew;
char* protocoloReady;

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

void* funcion_servidorCPU(void* arg){

    //Saco la info de la struct
        hilo_servidorCPU hiloServidor = *(hilo_servidorCPU*) arg;
        free(arg);

        t_log* log;

        //Conecto dispatch e interrupt
        int kernelDispatch_fd = iniciar_servidor(hiloServidor.PUERTODISPATCH,log);
        int kernelInterrupt_fd = iniciar_servidor(hiloServidor.PUERTOINTERRUPT,log);
        
        while (1) {
            int clienteDispatch_fd = esperar_cliente(kernelDispatch_fd,log); 
            int clienteInterrupt_fd = esperar_cliente(kernelInterrupt_fd,log); 

            if (clienteDispatch_fd == -1 && clienteInterrupt_fd == -1) {
                continue; 
            }

            Interrupt* interrupt = malloc(sizeof(interrupt));
            interrupt -> inProcess = false;
            interrupt -> socketInterrupt = kernelInterrupt_fd;

            aniadirLista(&listaDeInterrupt,interrupt);

            CortoPlazo* cortoPlazo = malloc(sizeof(CortoPlazo));
            cortoPlazo->protocolo = hiloServidor.protocolo;
            cortoPlazo->socketDispatch = kernelDispatch_fd;
            cortoPlazo->datosInterrupt = interrupt;

            pthread_t threadServidorCPU;
            pthread_create(&threadServidorCPU, NULL, planificaionCortoPlazo, cortoPlazo);
            pthread_detach(threadServidorCPU);
        }

}

void* conectar_kernel_memoria(void *arg){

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

PCB inicializarPCB(int PID, int estimacionInicial){

    PCB pcbActual;

    pcbActual.PID = PID;
    pcbActual.PC=0;
    pcbActual.rafagaEstimada = estimacionInicial;
    
    for (int i = 0; i < 5; i++) {
        pcbActual.MT[i] = 0;

        pcbActual.ME[i] = malloc(sizeof(Estado));
        pcbActual.ME[i]->tipo = i;
        pcbActual.ME[i]->cantidadDeVecesQueEntro = 0;
    }

    pcbActual.ME[NEW]->cantidadDeVecesQueEntro++;
    pcbActual.ME[READY]->cantidadDeVecesQueEntro++;
    pcbActual.estadoActual = READY;

    return pcbActual;
}

void freePCB(PCB pcb) {
    for (int i = 0; i < 5; i++) {
        if (pcb.ME[i] != NULL) {
            free(pcb.ME[i]);
        }
    }
}

void mostrarMetricasDeEstado(t_log* logger,PCB pcb){

    log_trace(logger, "Metricas de estado de PID: %d\n", pcb.PID);

        log_trace(logger, "Veces que entro a NEW: %d", pcb.ME[NEW]->cantidadDeVecesQueEntro);
        log_trace(logger, "Tiempo en NEW: %d\n", pcb.MT[NEW]);

        log_trace(logger, "Veces que entro a READY: %d", pcb.ME[READY]->cantidadDeVecesQueEntro);
        log_trace(logger, "Tiempo en READY: %d\n", pcb.MT[READY]);

        log_trace(logger, "Veces que entro a SUSP: %d", pcb.ME[SUSP]->cantidadDeVecesQueEntro);
        log_trace(logger, "Tiempo en SUSP: %d\n", pcb.MT[SUSP]);

        log_trace(logger, "Veces que entro a EXEC: %d", pcb.ME[EXEC]->cantidadDeVecesQueEntro);
        log_trace(logger, "Tiempo en EXEC: %d\n", pcb.MT[EXEC]);

        log_trace(logger, "Veces que entro a EXIT: %d", pcb.ME[EXIT]->cantidadDeVecesQueEntro);
        log_trace(logger, "Tiempo en EXIT: %d\n", pcb.MT[EXIT]);
}