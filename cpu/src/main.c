#include "main.h"
#define ver "v1.0"
t_log* loggerCpu;
int main(void) {

    
    // log* loggerCpu;
    loggerCpu = iniciar_logger("cpu.log", "CPU_LOG");
    t_config* configCpu;
	configCpu = iniciar_config("cpu.config"); //! Lo cambie para mi PC
	
    pthread_t thread;

    //Creo el hilo para que el kernel envie el pcb con las instrucciones
        pthread_create(&thread, NULL, conectar_cpu_kernel_dispatch, configCpu);
        pthread_join(thread, NULL);

    //Creo el hilo para que el kernel envie las interrupciones
        pthread_create(&thread, NULL, conectar_cpu_kernel_interrupt, configCpu);
        pthread_join(thread, NULL);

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
       //TODO: char* valorMemoria, handshake?¿;

    ipMemoria = config_get_string_value(arg, "IP_MEMORIA");
    puertoMemoria = config_get_string_value(arg, "PUERTO_MEMORIA");

        //TODO: valorMemoria = config_get_string_value(arg, "CLAVE")handshake?¡;

    conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);

    //paquete(conexionMemoria);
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

    liberar_conexion(conexionMemoria);

    return NULL;
}



void *conectar_cpu_kernel_interrupt(void *arg){

    int conexionKernel;
    char* ipKernel;
    char* puertoKernelInterrupt;

    ipKernel = config_get_string_value(arg, "IP_KERNEL");
    puertoKernelInterrupt = config_get_string_value(arg, "PUERTO_KERNEL_INTERRUPT");
    

    conexionKernel = crear_conexion(ipKernel, puertoKernelInterrupt);

    //paquete(conexionKernel);
    int confirmacion = mandarHandshake("CPU","Bidireccional",ver,conexionKernel);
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
void *conectar_cpu_kernel_dispatch(void *arg) {
    char* ipKernel = config_get_string_value(arg, "IP_KERNEL");
    char* puertoKernelDispatch = config_get_string_value(arg, "PUERTO_KERNEL_DISPATCH");

    int conexionKernel = crear_conexion(ipKernel, puertoKernelDispatch);

    int confirmacion = mandarHandshake("CPU", "Bidireccional", ver, conexionKernel);
    switch (confirmacion) {
        case 1:
            printf("Conexión con Kernel (dispatch) exitosa!!!\n");
            break;
        case 0:
            printf("Header inválido\n");
            return NULL;
        case -1:
            printf("Versiones incompatibles\n");
            return NULL;
        default:
            printf("Error desconocido al hacer handshake con Kernel (dispatch)\n");
            return NULL;
    }

    
    while (1) {
        PCB* pcb = deserializar_pcb(conexionKernel); // <- Este recibe desde el socket
        log_info(loggerCpu, "Recibí PCB con PID: %d y PC: %d", pcb->PID, *(pcb->PC));

        ejecutar_ciclo_instruccion(pcb, conexionKernel);

        destruir_pcb(pcb);
    }

    
    return NULL;
}


void ejecutar_ciclo_instruccion(PCB* pcb, int socket_kernel_dispatch) {
     bool terminar = false;

    while (!terminar) {
        log_info(loggerCpu, "## PID: %d - FETCH - Program Counter: %d", pcb->PID, *(pcb->PC));

        // Pedir instrucción a memoria (simulado)
        char* instruccion = pedir_instruccion_a_memoria(pcb->PID, *(pcb->PC)); // definir

        log_info(loggerCpu, "## PID: %d - Ejecutando: %s", pcb->PID, instruccion);

        if (strncmp(instruccion, "NOOP", 4) == 0) {
            usleep(1000 * 1000); // Simular ejecución
        } else if (strncmp(instruccion, "EXIT", 4) == 0) {
            terminar = true;
            enviar_pcb_a_kernel(socket_kernel_dispatch, pcb, "EXIT"); // definir
        } else if (strncmp(instruccion, "IO", 2) == 0) {
            terminar = true;
            enviar_pcb_a_kernel(socket_kernel_dispatch, pcb, "IO"); // definir
        }

        if (!terminar) {
            (*(pcb->PC))++; // Si no fue GOTO, actualizás el PC
        }

        free(instruccion); // liberar instrucción
    }
}


void enviar_pcb_a_kernel(int socket_kernel_dispatch, PCB* pcb, const char* motivo) {
    // Primero serializamos el PCB
    int size_serializado;
    void* stream_pcb = serializar_pcb(pcb, &size_serializado);

    // Armamos el paquete (esto puede variar según tu protocolo)
    t_paquete* paquete = crear_paquete(); // <-- depende de tu implementación
    agregar_a_paquete(paquete, stream_pcb, size_serializado);
    agregar_a_paquete(paquete, motivo, strlen(motivo) + 1); // agregás el motivo (EXIT/IO/etc)

    // Enviamos al Kernel por socket
    enviar_paquete(paquete, socket_kernel_dispatch);

    // Liberamos
    eliminar_paquete(paquete);
    free(stream_pcb);
}