#define ver "v1.0"
int conexionMemoria;
int conexionKernelDispatch;
int conexionKernelInterrupt;

char* pedir_instruccion_a_memoria(int pid, int program_counter) {
    
    // 1. Creamos paquete
    t_paquete* paquete = crear_paquete(); // crear_paquete() solo
    paquete->codigo_operacion = PEDIR_INSTRUCCION; // ¡Seteás a mano el código!

    // 2. Serializamos estructura
    t_pedido_instruccion pedido;
    pedido.pid = pid;
    pedido.program_counter = program_counter;

    agregar_a_paquete(paquete, &pedido, sizeof(t_pedido_instruccion));

    // 3. Enviamos paquete completo
    enviar_paquete(paquete, conexionMemoria);

    // 4. Liberamos
    eliminar_paquete(paquete);

    // 5. Recibimos la instrucción
    char* instruccion = recibir_mensaje(conexionMemoria);

    if (instruccion == NULL) {
        log_error(loggerCpu, "Error al recibir instrucción desde Memoria");
        return NULL;
    }

    log_info(loggerCpu, "PID: %d - FETCH - Instrucción recibida: %s", pid, instruccion);

    return instruccion;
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



void *conectar_cpu_kernel_interrupt(void *arg){

    int conexionKernelInterrupt;
    char* ipKernel;
    char* puertoKernelInterrupt;

    ipKernel = config_get_string_value(arg, "IP_KERNEL");
    puertoKernelInterrupt = config_get_string_value(arg, "PUERTO_KERNEL_INTERRUPT");
    

    conexionKernelInterrupt = crear_conexion(ipKernel, puertoKernelInterrupt);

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

    int conexionKernelDispatch = crear_conexion(ipKernel, puertoKernelDispatch);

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
        
        PCB* pcb = deserializar_pcb(conexionKernelDispatch); 
        log_info(loggerCpu, "Recibí PCB con PID: %d y PC: %d", pcb->PID, *(pcb->PC));

        ejecutar_ciclo_instruccion(pcb, conexionKernelDispatch);

        destruir_pcb(pcb);
    }

    
    return NULL;
}


void ejecutar_ciclo_instruccion(PCB* pcb) {
    bool terminar = false;

    while (!terminar) {
        log_info(loggerCpu, "## PID: %d - FETCH - Program Counter: %d", pcb->PID, *(pcb->PC));

        char* instruccion = pedir_instruccion_a_memoria(pcb->PID, *(pcb->PC));
        log_info(loggerCpu, "## PID: %d - Ejecutando: %s", pcb->PID, instruccion);

        if (strncmp(instruccion, "NOOP", 4) == 0) {
            usleep(1000 * 1000); // 1 segundo
        } 
        else if (strncmp(instruccion, "EXIT", 4) == 0) {
            terminar = true;
            enviar_pcb_a_kernel(conexionKernelDispatch, pcb, "EXIT");
        } 
        else if (strncmp(instruccion, "IO", 2) == 0) {
            terminar = true;
            enviar_pcb_a_kernel(conexionKernelDispatch, pcb, "IO");
        }
        else if (strncmp(instruccion, "GOTO", 4) == 0) {
            int nuevoPC;
            sscanf(instruccion + 5, "%d", &nuevoPC);
            *(pcb->PC) = nuevoPC;
        }
        else if (strncmp(instruccion, "INIT_PROC", 9) == 0) {
            terminar = true;
            enviar_pcb_a_kernel(conexionKernelDispatch, pcb, "INIT_PROC");
        }
        else if (strncmp(instruccion, "DUMP_MEMORY", 11) == 0) {
            terminar = true;
            enviar_pcb_a_kernel(conexionKernelDispatch, pcb, "DUMP_MEMORY");
        }
        else if (strncmp(instruccion, "READ", 4) == 0) {
            // simula lectura
            log_info(loggerCpu, "PID: %d - Acción: LEER - (Simulado)", pcb->PID);
        }
        else if (strncmp(instruccion, "WRITE", 5) == 0) {
            // simula escritura
            log_info(loggerCpu, "PID: %d - Acción: ESCRIBIR - (Simulado)", pcb->PID);
        }

        if (!terminar && strncmp(instruccion, "GOTO", 4) != 0) {
            (*(pcb->PC))++;
        }

        free(instruccion);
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
