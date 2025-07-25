#include "main.h"
#define ver "v1.0"

bool suspReadyVacio = true;
sem_t esperandoLargoPlazo;

ColaNew* colaRecienIngresados = NULL; 
sem_t semaforoColaRecienIngresados;
sem_t mutexRecienIngresados;

ColaNew* colaNew = NULL;  
sem_t semaforoColaNew;
sem_t mutexNew;

ColaReady* colaReady = NULL;    
sem_t semaforoColaReady;
sem_t mutexReady;

t_queue* colaSuspReady;
sem_t semaforoSuspReady;
sem_t mutexSuspReady;

ColaExit* colaExit = NULL;
sem_t semaforoColaExit;
sem_t mutexExit;

sem_t semaforoSeLiberoMemoria;
sem_t esperaInterrupt;

ListaInterrupt* listaDeInterrupt = NULL;
sem_t mutexInterrupt;

t_dictionary* dispositivoIO;

float rafagaEstimadaInicial;
char* protocoloNew;
char* protocoloReady;
char* IPMemoria;
char* puertoMemoria;
char* puertoDispatch;
char* puertoInterrupt;
char* puertoIO;
int TIEMPOSLEEP;
float alfaRafaga;
t_log_level logLevel;

int contadorPID = 1;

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

        t_log* log = NULL;

        //Conecto dispatch e interrupt
        
        
        int kernelDispatch_fd = iniciar_servidor(puertoDispatch,log);
        int kernelInterrupt_fd = iniciar_servidor(puertoInterrupt,log);
        
        while (1) {
            int clienteDispatch_fd = esperar_cliente(kernelDispatch_fd,log); 
            int clienteInterrupt_fd = esperar_cliente(kernelInterrupt_fd,log); 

            if (clienteDispatch_fd == -1 && clienteInterrupt_fd == -1) {
                continue; 
            }

            Interrupt* interrupt = malloc(sizeof(Interrupt));
            interrupt -> inProcess = false;
            interrupt -> socketInterrupt = clienteInterrupt_fd;
            handshake* saludo = recibirHandshake(clienteInterrupt_fd,ver);
            interrupt->nombreCPU = saludo->identificador;

            aniadirLista(&listaDeInterrupt,interrupt);

            CortoPlazo* cortoPlazo = malloc(sizeof(CortoPlazo));
            cortoPlazo->socketDispatch = clienteDispatch_fd;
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

PCB* inicializarPCB(int estimacionInicial, Proceso* proceso){

    PCB* pcbActual = malloc(sizeof(PCB));

    pcbActual->proceso = proceso;
    pcbActual->PID = proceso->PID;
    pcbActual->PC=0;
    pcbActual->rafagaEstimada = estimacionInicial;

    for (int i = 0; i < 8; i++) {
        pcbActual->MT[i] = temporal_create();
        temporal_stop(pcbActual->MT[i]);
        pcbActual->ME[i] = 0;
    }

	temporal_resume (pcbActual->MT[NEW]);

    pcbActual->tiempoEjecucionCPU = temporal_create();
    temporal_stop(pcbActual->tiempoEjecucionCPU);

    pcbActual->ME[NEW]++;
    pcbActual->estadoActual = NEW;

    return pcbActual;
}

void freePCB(PCB* pcb) {

    for (int i = 0; i < 8; i++) {
        if (pcb->MT[i] != NULL) {
            temporal_destroy(pcb->MT[i]);
            pcb->MT[i] = NULL;
        }
    }

    if (pcb->tiempoEjecucionCPU != NULL) {
        temporal_destroy(pcb->tiempoEjecucionCPU);
        pcb->tiempoEjecucionCPU = NULL;
    }

    if (pcb->proceso != NULL) {
        if (pcb->proceso->path != NULL) {
            //free(pcb->proceso->path);
            pcb->proceso->path = NULL;
        }
        free(pcb->proceso);
        pcb->proceso = NULL;
    }

    free(pcb);
    pcb = NULL;
}

void* funcion_servidorIO(void* arg){

        t_log* log = log_create("servidoreIO.log","crearlogger" ,1,LOG_LEVEL_INFO);
        
        int kernelIO_fd = iniciar_servidor(puertoIO,log);
        
        while (1) {
            int clienteIO_fd = esperar_cliente(kernelIO_fd,log);  

            if (clienteIO_fd == -1) {
                continue; 
            }

            handshake* saludo = recibirHandshake(clienteIO_fd,ver);
            nodoIO* nodo_IO;
            datosIO* datos = malloc(sizeof(datosIO));
            datos->socket=clienteIO_fd;
            //Si no existe este dispositivo
            if(!dictionary_has_key(dispositivoIO, saludo->identificador)){
                nodo_IO = malloc(sizeof(nodoIO));
                nodo_IO->peticiones=queue_create();
                nodo_IO->peticionActual = NULL;
                nodo_IO->nombreDispositivo = strdup(saludo->identificador);
                sem_init(&nodo_IO->semaforoPeticiones, 0, 0);
                sem_init(&nodo_IO->mutex, 0, 1);
                nodo_IO->cantidadIOs = 1;
                
                dictionary_put (dispositivoIO, saludo->identificador, nodo_IO);
            }
            //Si si existe
            else{
                nodo_IO = dictionary_get(dispositivoIO, saludo->identificador);
                nodo_IO->cantidadIOs++;
            }
            datos->nodo = nodo_IO;

            pthread_t threadServidorIO;
            pthread_create(&threadServidorIO, NULL, atenderIO, datos);
            pthread_detach(threadServidorIO);
            free(saludo);
        }

}


