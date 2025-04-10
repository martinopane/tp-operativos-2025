
#include "main.h"

int main(void) {

    //Crear datos
        int conexionMemoria;
        char* ipMemoria;
        char* puertoMemoria;
        char* valorMemoria;

        t_log* loggerKernel;
        t_config* configKernel;
        
        loggerKernel = iniciar_logger();
        configKernel = iniciar_config();
	
    //Inicializar datos
        ipMemoria = config_get_string_value(configKernel, "IP_MEMORIA");
        puertoMemoria = config_get_string_value(configKernel, "PUERTO_MEMORIA");
        valorMemoria = config_get_string_value(configKernel, "CLAVE");

    conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);

	log_info(loggerKernel, "Valor leido de config: %s", valorMemoria);

	enviar_mensaje(valorMemoria, conexionMemoria);
    paquete(conexionMemoria);

	terminar_programa(conexionMemoria, loggerKernel, configKernel);
	
}



t_config* iniciar_config(void)
{
	t_config* nuevo_config = config_create("/home/utnso/tp-2025-1c-Mac-nnifico/kernel/kernel.config");
	if (nuevo_config == NULL)
	{
		perror("Algo raro paso con la config.");
		exit(EXIT_FAILURE);
	}
	
	return nuevo_config;
}

void paquete(int conexion)
{
    // Ahora toca lo divertido!
    char* leido = NULL;
    t_paquete* paquete = crear_paquete();


    // Leemos y esta vez agregamos las lineas al paquete
    leido = readline("> ");
    while(strcmp(leido, "") != 0){
        agregar_a_paquete(paquete, leido, strlen(leido) + 1);
        free(leido);
        leido = readline("> ");
    }

    // ¡No te olvides de liberar las líneas y el paquete antes de regresar!
    free(leido);

    //ENVIAR PAQUETE
    enviar_paquete(paquete, conexion);

    //ELIMINAR PAQUETE
    eliminar_paquete(paquete);

}




t_log* iniciar_logger(void)
{
	t_log* nuevo_logger = log_create("kernel.log", "KL_LOG", 1, LOG_LEVEL_INFO);
	if (nuevo_logger == NULL)
	{
		perror("Algo raro paso con el Log.");
		exit(EXIT_FAILURE);
	}
	
	return nuevo_logger;
}



void terminar_programa(int conexionMemoria, t_log* logger, t_config* config)
{

    log_destroy(logger);
	config_destroy(config);
	liberar_conexion(conexionMemoria);
}
