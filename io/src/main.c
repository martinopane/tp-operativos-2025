#include "main.h"
#define ver "v1.0"

int main(int argc,char *argv[]) //cantidad de argumentos que recibe y los argumentos como tal ej
{   
    if (argc < 2)
    {   
        printf("Se ingresaron menos argumentos que los esperados");
        return EXIT_FAILURE;
    }
    char *nombreDispIO=argv[1]; //guardamos el nombre de la IO

    t_config *config = config_create("io.config");
        if (!config) {
            printf("Error al leer io.config\n");
            return EXIT_FAILURE;
        }

    conectar_Disp_IO_Kernel(nombreDispIO,config);

        while (1) {
            char* instr = recibir_instruccion(conexionKernel);
            procesar_instruccion(instr); //! Hay que ver estas funciones con las syscalls luego, yo solo 
                                         //! ASUMO que estan hechas
            free(instr);
        }


    config_destroy(config);

    return EXIT_SUCCESS;
}

void conectar_Disp_IO_Kernel(char *nombreIO,t_config *config)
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

    liberar_conexion(conexionKernel);
    return NULL;
}

void procesar_instruccion(unsigned int tiempoUsandoDispositivo)
    {
        usleep(tiempoUsandoDispositivo);  //!fijarse con CPU que tipo pasan
    }
