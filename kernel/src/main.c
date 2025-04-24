#include "utilsKernel.c"
#define ver "v1.0"

int main() {
    ColaNew miCola;
    inicializarCola(&miCola);

    PCB pcb1 = { .PID = 1, .PC = NULL, .ME = NULL, .MT = {0, 0} };
    Proceso proceso1 = { "Proceso A", 5 };

    queue(&miCola, pcb1, proceso1);

    PCB sacado = dequeue(&miCola);
    printf("PID sacado: %d\n", sacado.PID);

    return 0;
}

/* int main(void) {

    logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG); //!es para que el paquete no se rompa

    t_log* loggerKernel;
    loggerKernel = iniciar_logger("kernel.log", "KL_LOG");
        t_config* configKernel;
    configKernel = iniciar_config("kernel.config"); //! Le cambie la direccion para mi maquina
	
    //Hilo para que kernel sea cliente de memoria
        pthread_t threadMemoria;
        pthread_create(&threadMemoria, NULL, conectar_kernel_memoria, configKernel);
    
	void iterator(char* value);

    //Creo el hilo de conexion con IO
        char* puertoIO = config_get_string_value(configKernel,"PUERTO_ESCUCHA_IO");
        hilo_servidor* kernelIO = inicializar_hilo_servidor(puertoIO, loggerKernel);
        pthread_t threadIO;
        pthread_create(&threadIO, NULL, funcion_servidor, kernelIO);

    //Creo el hilo de conexion con CPU DISPATCH
        char* puertoCPUDispatch = config_get_string_value(configKernel,"PUERTO_ESCUCHA_DISPATCH");
        hilo_servidor* kernelCPUDispatch = inicializar_hilo_servidor(puertoCPUDispatch, loggerKernel);
        pthread_t threadCPUDispatch;
        pthread_create(&threadCPUDispatch, NULL, funcion_servidor, kernelCPUDispatch);

    //Creo el hilo de conexion con CPU INTERRUPT
        char* puertoCPUInterrupt = config_get_string_value(configKernel,"PUERTO_ESCUCHA_INTERRUPT");
        hilo_servidor* kernelCPUInterrupt = inicializar_hilo_servidor(puertoCPUInterrupt, loggerKernel);
        pthread_t threadCPUInterrupt;
        pthread_create(&threadCPUInterrupt, NULL, funcion_servidor, kernelCPUInterrupt);

    //Espero a que terminen los hilos
        pthread_join(threadIO, NULL);
        pthread_join(threadCPUDispatch, NULL);
        pthread_join(threadCPUInterrupt, NULL);

}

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

*/
