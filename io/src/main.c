#include "main.h"
#define ver "v1.0"

int main()
{
    t_log *loggerIO;
    loggerIO = iniciar_logger("io.log", "IO_LOG");

        if (logger == NULL) 
		    {
			    abort();
		    }

    t_config *configIO;
    configIO = iniciar_config("io.config");

    while (1)
    {
        leer_consola(loggerIO); //leemos cual es el disIO a conectar

    }
    
    



    pthread_join(threadKernel,NULL);

    log_destroy(loggerIO);
    config_destroy(configIO);
}

void *conectar_Disp_IO_Kernel(void *arg)
{

    int conexionKernel;
    char *ipKernel;
    char *puertoKernel;

    ipKernel = config_get_string_value(arg, "IP_KERNEL");
    puertoKernel = config_get_string_value(arg, "PUERTO_KERNEL");

    conexionKernel = crear_conexion(ipKernel, puertoKernel);

    //paquete(conexionKernel);
    int confirmacion = mandarHandshake("IO","maestro-esclavo",ver,conexionKernel);
    switch (confirmacion) {
        case 1:
            printf("Conexion exitosa!!!\n");
            break;
        case 0:
            printf("Esta mal el header\n");
            break;
        case -1:
            printf("Versiones incompatibles\n");
            break;
        default:
            printf("Error exception: Error desconocido a la hora de mandar el handshake\n");
            break;
    }

    liberar_conexion(conexionKernel);

    return NULL;
}

void leer_consola(t_log* logger)
{
	char* leido;

	leido = readline("> ");

	while (strcmp(leido,""))
	{	
		log_info(logger,"%s",leido);
		leido = readline("> ");
	}
	
	free(leido);
}