#include "main.h"

int main(void) {

    logger = log_create("memoria.log", "logger", 1, LOG_LEVEL_DEBUG);

    t_log* loggerKernel;
    t_config* configKernel;
        
    loggerKernel = iniciar_logger("kernel.log", "KL_LOG");
    configKernel = iniciar_config("kernel.config"); //! Lo cambie para mi maquina
    
    pthread_t thread; //!Hablarlo, y lo del log de hello

    pthread_create(&thread, NULL, conectar_kernel_memoria, configKernel);

    const char * PUERTO = config_get_string_value(configKernel,"PUERTO_ESCUCHA");
	int kernel_fd = iniciar_servidor(PUERTO, loggerKernel);
	log_info(loggerKernel, "Kernel lista para recibir al Cliente");
    
	 while (1) {
 
        int cliente_fd = esperar_cliente(kernel_fd, loggerKernel); 

        if (cliente_fd == -1) {
            continue; 
        }

        datos_atender_cliente* cliente = malloc(sizeof(datos_atender_cliente));
        cliente->cliente_fd = cliente_fd;
        cliente->logger = loggerKernel;

        
        pthread_create(&thread, NULL, atender_cliente, cliente);
        pthread_detach(thread);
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

    paquete(conexionMemoria);

    liberar_conexion(conexionMemoria);

    return NULL;
}


