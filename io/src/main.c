#include <utils/hello.h>

int main() {
    int conexionKernel;
    char* ipKernel;
    char* puertoKernel;
    char* valorKernel;

    t_log* loggerIO;
    loggerIO = iniciar_logger("io.log", "IO_LOG");
    t_config* configIO;
    configIO = iniciar_config("io.config");
	
    ipKernel = config_get_string_value(configIO, "IP_KERNEL");
    puertoKernel = config_get_string_value(configIO, "PUERTO_KERNEL");
    valorKernel = config_get_string_value(configIO, "CLAVE");

    log_info(loggerIO, "el valor leido de la config es: %s", valorKernel);

    conexionKernel = crear_conexion(ipKernel, puertoKernel);

    paquete(conexionKernel);

	terminar_programa(conexionKernel, loggerIO, configIO);
}
