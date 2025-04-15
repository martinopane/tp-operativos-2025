#include "main.h"

int main(void) {

    
    t_log* loggerCpu;
    t_config* configCpu;
    
    loggerCpu = iniciar_logger("cpu.log", "CPU_LOG");
	configCpu = iniciar_config("cpu.config"); //! Lo cambie para mi PC
	
    pthread_t thread;
   // pthread_t threadKernel;
    pthread_create(&thread, NULL, conectar_cpu_memoria, configCpu);
    pthread_join(thread, NULL);
    pthread_create(&thread, NULL, conectar_cpu_kernel, configCpu);
    pthread_join(thread, NULL);
  //  pthread_detach(threadKernel);
  //  pthread_detach(thread);

    log_destroy(loggerCpu);
    config_destroy(configCpu);
	
}

void *conectar_cpu_memoria(void *arg){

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



void *conectar_cpu_kernel(void *arg){

    int conexionKernel;
    char* ipKernel;
    char* puertoKernel;
       //TODO: char* valorMemoria;

    ipKernel = config_get_string_value(arg, "IP_KERNEL");
    puertoKernel = config_get_string_value(arg, "PUERTO_KERNEL");
        //TODO: valorMemoria = config_get_string_value(arg, "CLAVE");

    conexionKernel = crear_conexion(ipKernel, puertoKernel);

    paquete(conexionKernel);

    liberar_conexion(conexionKernel);

    return NULL;
}





