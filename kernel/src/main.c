
#include "main.h"

int main(void) {

    
    int conexionMemoria;
    char* ipMemoria;
    char* puertoMemoria;
    char* valorMemoria;

    t_log* loggerKernel;
    t_config* configKernel;
        
    loggerKernel = iniciar_logger("kernel.log", "KL_LOG");
    configKernel = iniciar_config("/home/utnso/tp-2025-1c-Mac-nnifico/kernel/kernel.config");
	
    ipMemoria = config_get_string_value(configKernel, "IP_MEMORIA");
    puertoMemoria = config_get_string_value(configKernel, "PUERTO_MEMORIA");
    valorMemoria = config_get_string_value(configKernel, "CLAVE");

    conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);


    paquete(conexionMemoria);

	terminar_programa(conexionMemoria, loggerKernel, configKernel);
	
}


