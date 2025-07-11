#include "main.h"
#define ver "v1.0"

int main(int argc,char *argv[]) //cantidad de argumentos que recibe y los argumentos como tal ej
{   
    // if (argc < 2)
    // {   
    //     printf("Se ingresaron menos argumentos que los esperados\n");
    //     return EXIT_FAILURE;
    // }
    
    t_config *config = config_create("io.config");
    if (!config) {
        printf("Error al leer io.config\n");
        return EXIT_FAILURE;
        }
    
    char *nombreDispIO="DISCO";//argv[1];
    char *nombreLog="DISCO.log";//string_from_format("%s.log",argv[1]); //para que sea un .log
    t_log *logger = log_create(nombreLog,"crearlogger" ,1,LOG_LEVEL_INFO);
    
    log_info(logger, "Iniciando dispositivo de IO: %s", nombreDispIO);

    if (logger == NULL) {
		    printf("Error al crear el log\n");
            return EXIT_FAILURE;		  
        }

    conectar_Disp_IO_Kernel(nombreDispIO,config,logger);

    config_destroy(config);
    log_destroy(logger);
    free(nombreLog);
    return EXIT_SUCCESS;
}

void conectar_Disp_IO_Kernel(char *nombreIO,t_config *config,t_log *logger)
{
    int conexionKernel;
    char *ipKernel;
    char *puertoKernel;

    ipKernel = config_get_string_value(config, "IP_KERNEL");
    puertoKernel = config_get_string_value(config, "PUERTO_KERNEL");

    conexionKernel = crear_conexion(ipKernel, puertoKernel);

    //paquete(conexionKernel);
    int confirmacion = mandarHandshake(nombreIO,"maestro-esclavo",ver,conexionKernel);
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

    while (1)
    {   
        t_info_IO info_IO;
        int flag=0;
        uint32_t tiempo;
        int pid;
        
        int bytesRecibidos_1 = recv(conexionKernel,&tiempo,sizeof(uint32_t),0);
        int bytesRecibidos_2 = recv(conexionKernel,&pid,sizeof(int),0);

        if ((bytesRecibidos_1 == sizeof(uint32_t)) && (bytesRecibidos_2 == sizeof(int))) //comprobamos si devuelve correctamente
        {   
            log_info(logger, "## PID: %d - Inicio de IO - Tiempo: %d", pid, tiempo);
            usleep(tiempo); //* simulamos operación 
            log_info(logger, "## PID: %d - Fin de IO", pid);
            flag=1;
            send(conexionKernel,&flag,sizeof(flag),0);
        }
    } 
    

    liberar_conexion(conexionKernel);
}


