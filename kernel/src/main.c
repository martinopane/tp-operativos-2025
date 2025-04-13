
#include "main.h"

   t_log* loggerKernel;

int main(void) {

    
    // int conexionMemoria;
    // char* ipMemoria;
    // char* puertoMemoria;
    // char* valorMemoria;

    t_config* configKernel;
        
    loggerKernel = iniciar_logger("kernel.log", "KL_LOG");
    configKernel = iniciar_config("kernel.config"); //! Lo cambie para mi maquina
	
    // ipMemoria = config_get_string_value(configKernel, "IP_MEMORIA");
    // puertoMemoria = config_get_string_value(configKernel, "PUERTO_MEMORIA");
    // valorMemoria = config_get_string_value(configKernel, "CLAVE");

    // conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);

    // paquete(conexionMemoria);
    log_info(loggerKernel,"Voy a entrar al hilo");
    pthread_t thread;
    log_info(loggerKernel,"Voy a entrar al hilo2");
    pthread_create(&thread, NULL, conectar_cliente, configKernel);

    log_info(loggerKernel, "Despues del hilo");
	//terminar_programa(conexionMemoria, loggerKernel, configKernel);
    
    pthread_join(thread, NULL); //Esperar a que termine el hilo
    log_destroy(loggerKernel);
	config_destroy(configKernel);
	
}

void *conectar_cliente(void *arg){

    log_info(loggerKernel,"Entre al hilo");
    int conexionMemoria;
    char* ipMemoria;
    char* puertoMemoria;
    //char* valorMemoria;

    ipMemoria = config_get_string_value(arg, "IP_MEMORIA");
    puertoMemoria = config_get_string_value(arg, "PUERTO_MEMORIA");
    //valorMemoria = config_get_string_value(arg, "CLAVE");

    conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);

    paquete(conexionMemoria);

    liberar_conexion(conexionMemoria);

    return NULL;
}


