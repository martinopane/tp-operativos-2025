#include "main.h"
#define ver "v1.0"

int main(void) {

    
    t_log* loggerCpu = iniciar_logger("cpu.log", "CPU_LOG");
    t_config* configCpu;
	configCpu = iniciar_config("cpu.config"); //! Lo cambie para mi PC
	
    pthread_t thread;

    //Creo el hilo para que el kernel envie el pcb con las instrucciones
    //     pthread_create(&thread, NULL, conectar_cpu_kernel_dispatch, configCpu);
    //     pthread_join(thread, NULL);

    // //Creo el hilo para que el kernel envie las interrupciones
    //     pthread_create(&thread, NULL, conectar_cpu_kernel_interrupt, configCpu);
    //     pthread_join(thread, NULL);

        log_info(loggerCpu,"Comienza memoria"); 
        //! ver porque siempre hay que esperar que termine kernel, para usar memoria,
        //! deberian correr en simultaneo
        
    //Creo el hilo para ser cliente con memoria

        pthread_create(&thread, NULL, conectar_cpu_memoria, configCpu);
        pthread_join(thread, NULL);        

    //Libero
        log_destroy(loggerCpu);
        config_destroy(configCpu);
	
}

void *conectar_cpu_memoria(void *arg){

    int conexionMemoria;
    char* ipMemoria;
    char* puertoMemoria;
       

    ipMemoria = config_get_string_value(arg, "IP_MEMORIA");
    puertoMemoria = config_get_string_value(arg, "PUERTO_MEMORIA");

    conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);
    int confirmacion = mandarHandshake("CPU","bidireccional",ver,conexionMemoria);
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



    return NULL;
}