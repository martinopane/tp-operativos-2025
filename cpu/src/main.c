#include "main.h"

int main(void) {

    int conexionMemoria;
    char* ipMemoria;
	char* puertoMemoria;
	char* valorMemoria;

    t_log* loggerCpu;
    t_config* configCpu;
    
    loggerCpu = iniciar_logger();
	configCpu = iniciar_config();
	

    ipMemoria = config_get_string_value(configCpu, "IP_MEMORIA");
	puertoMemoria = config_get_string_value(configCpu, "PUERTO_MEMORIA");
	valorMemoria = config_get_string_value(configCpu, "CLAVE");
    conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);
	log_info(loggerCpu, "Valor leido de config: %s", valorMemoria);

	enviar_mensaje(valorMemoria, conexionMemoria);
    paquete(conexionMemoria);

	terminar_programa(conexionMemoria, loggerCpu, configCpu);
	
}



void terminar_programa(int conexionMemoria, t_log* logger, t_config* config)
{

    log_destroy(logger);
	config_destroy(config);
	liberar_conexion(conexionMemoria);
}
