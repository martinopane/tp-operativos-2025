#include <utils/hello.h>

int main() {
    int conexionKernel;
    char* ipKernel;
    char* puertoKernel;
    char* valorKernel;

    t_log* loggerIO;
    t_config* configIO;
        
    loggerIO = iniciar_logger("io.log", "IO_LOG");
    configIO = iniciar_config("/home/utnso/tp-2025-1c-Mac-nnifico/io/io.config");
	
    ipKernel = config_get_string_value(configIO, "IP_MEMORIA");
    puertoKernel = config_get_string_value(configIO, "PUERTO_MEMORIA");
    valorKernel = config_get_string_value(configIO, "CLAVE");

    log_info(loggerIO, "el valor leido de la config es: %s", valorKernel);

    conexionKernel = crear_conexion(ipKernel, puertoKernel);

    paquete(conexionKernel);

	terminar_programa(conexionKernel, loggerIO, configIO);
}
