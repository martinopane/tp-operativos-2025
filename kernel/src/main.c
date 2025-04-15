#include "main.h"

int main(void) {

    logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG); //es para que el paquete no se rompa
    t_log* loggerKernel;
    t_config* configKernel;
    char*puerto;
        
    loggerKernel = iniciar_logger("kernel.log", "KL_LOG");
    configKernel = iniciar_config("kernel.config"); //! Lo cambie para mi maquina
    puerto = config_get_string_value(configKernel,"PUERTO_ESCUCHA");
	
    pthread_t threadCliente;
    pthread_create(&threadCliente, NULL, conectar_kernel_memoria, configKernel);
   
    
	void iterator(char* value);
    
	int kernel_fd = iniciar_servidor(puerto,loggerKernel);
    
	log_info(loggerKernel, "Kernel listo para recibir al cliente");
    
	 while (1) {
        int cliente_fd = esperar_cliente(kernel_fd,loggerKernel); 

        if (cliente_fd == -1) {
            continue; 
        }

        datos_atender_cliente* cliente = malloc(sizeof(datos_atender_cliente));
        cliente->cliente_fd = cliente_fd;
        cliente->logger = loggerKernel;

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

    paquete(conexionMemoria);

    liberar_conexion(conexionMemoria);

    return NULL;
}


