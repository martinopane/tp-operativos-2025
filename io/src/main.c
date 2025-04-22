#include "main.h"
#define ver "v1.0"

int main()
{
    t_log *loggerIO;
    loggerIO = iniciar_logger("io.log", "IO_LOG");
    t_config *configIO;
    configIO = iniciar_config("io.config");

    //! creamos el hilo para que IO sea cliente de Kernel
    pthread_t threadKernel;
    pthread_create(&threadKernel, NULL, conectar_IO_Kernel, configIO);
    
    pthread_join(threadKernel,NULL);

    log_destroy(loggerIO);
    config_destroy(configIO);
}

void *conectar_IO_Kernel(void *arg)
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