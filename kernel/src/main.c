#include "main.h"

int main(void) {

    t_log* loggerKernel;
    t_config* configKernel;
        
    loggerKernel = iniciar_logger("kernel.log", "KL_LOG");
    configKernel = iniciar_config("kernel.config"); //! Lo cambie para mi maquina
	
    pthread_t thread;
    pthread_create(&thread, NULL, conectar_kernel_memoria, configKernel);
    
    pthread_join(thread, NULL); //Esperar a que termine el hilo
    
    log_destroy(loggerKernel);
	config_destroy(configKernel);
	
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


