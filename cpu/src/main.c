#include "main.h"

int main(void) {

    int conexionMemoria;
    char* ipMemoria;
	char* puertoMemoria;
	char* valorMemoria;

    t_log* loggerCpu;
    t_config* configCpu;
    
    loggerCpu = iniciar_logger("cpu.log", "CPU_LOG");
	configCpu = iniciar_config("/home/utnso/tp-2025-1c-Mac-nnifico/cpu/cpu.config");
	

    ipMemoria = config_get_string_value(configCpu, "IP_MEMORIA");
	puertoMemoria = config_get_string_value(configCpu, "PUERTO_MEMORIA");
	valorMemoria = config_get_string_value(configCpu, "CLAVE");
	
    conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);
	

    paquete(conexionMemoria);

	terminar_programa(conexionMemoria, loggerCpu, configCpu);
	
}




