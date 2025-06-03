#define ver "v1.0"

#include "main.h"

#define PEDIR_INSTRUCCION 1
int conexionMemoria;
int conexionKernelDispatch;
int conexionKernelInterrupt;
t_log* loggerCpu;

char* pedir_instruccion_a_memoria(int pid, int program_counter) {
    t_pedido_instruccion pedido = { .pid = pid, .program_counter = program_counter };

    uint32_t size = sizeof(t_pedido_instruccion);
    void* buffer = malloc(size);
    memcpy(buffer, &pedido, size);

    uint32_t op_code = PEDIR_INSTRUCCION;
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);
    send(conexionMemoria, &size, sizeof(uint32_t), 0);
    send(conexionMemoria, buffer, size, 0);
    free(buffer);

    uint32_t tamanio_instr;
    recv(conexionMemoria, &tamanio_instr, sizeof(uint32_t), 0);

    char* instruccion = malloc(tamanio_instr);
    recv(conexionMemoria, instruccion, tamanio_instr, 0);

    log_info(loggerCpu, "PID: %d - FETCH - Instrucción recibida: %s", pid, instruccion);

    return instruccion;
}

void *conectar_cpu_memoria(void *arg){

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

    char* ipKernel;
    char* puertoKernelInterrupt;

    ipKernel = config_get_string_value(arg, "IP_KERNEL");
    puertoKernelInterrupt = config_get_string_value(arg, "PUERTO_KERNEL_INTERRUPT");
    

    conexionKernelInterrupt = crear_conexion(ipKernel, puertoKernelInterrupt);

    //paquete(conexionKernel);
    int confirmacion = mandarHandshake("CPU","Bidireccional",ver,conexionKernelInterrupt);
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

    liberar_conexion(conexionKernelInterrupt);

    return NULL;
}
void *conectar_cpu_kernel_dispatch(void *arg) {
    
    char* ipKernel = config_get_string_value(arg, "IP_KERNEL");
    char* puertoKernelDispatch = config_get_string_value(arg, "PUERTO_KERNEL_DISPATCH");

    conexionKernelDispatch = crear_conexion(ipKernel, puertoKernelDispatch);

    int confirmacion = mandarHandshake("CPU", "Bidireccional", ver, conexionKernelDispatch);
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
        int bytes_recibidos;
        void* buffer = recibir_buffer(&bytes_recibidos, conexionKernelDispatch);

        if (buffer == NULL) {
            log_error(loggerCpu, "Error al recibir el PCB desde Kernel (dispatch).");
            continue;
        }

        PCB* pcb = deserializar_pcb(buffer);
        free(buffer);

        log_info(loggerCpu, "Recibí PCB con PID: %d y PC: %d", pcb->PID, pcb->PC);

        ejecutar_ciclo_instruccion(pcb, conexionKernelDispatch);



        destruir_pcb(pcb);
    }

    
    return NULL;
}


void ejecutar_ciclo_instruccion(PCB* pcb,int conexionKernelDispatch) {
    bool terminar = false;

    while (!terminar) {
        if (check_interrupt()) {
            terminar = true;
            enviar_pcb_a_kernel(conexionKernelDispatch, pcb, "REPLANIFICAR");
            break;
        }

        log_info(loggerCpu, "## PID: %d - FETCH - Program Counter: %d", pcb->PID, (pcb->PC));

        char* instruccion = pedir_instruccion_a_memoria(pcb->PID, (pcb->PC));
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
            (pcb->PC) = nuevoPC;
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
            int direccion, cantidad;
            sscanf(instruccion + 5, "%d %d", &direccion, &cantidad);
            realizar_read_en_memoria(pcb->PID, direccion, cantidad);
            log_info(loggerCpu, "PID: %d - Acción: LEER - (Simulado)", pcb->PID);
        }
        else if (strncmp(instruccion, "WRITE", 5) == 0) {
            int direccion;
            char valor[64]; // suposición de tamaño máximo
            sscanf(instruccion + 6, "%d %s", &direccion, valor); // salta "WRITE "
            realizar_write_en_memoria(pcb->PID, direccion, valor);
        }

        if (!terminar && strncmp(instruccion, "GOTO", 4) != 0) {
            ((pcb->PC))++;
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

void realizar_read_en_memoria(int pid, int direccion_logica, int cantidad) {
    t_pedido_read pedido;
    pedido.pid = pid;
    pedido.direccion_logica = direccion_logica;
    pedido.cantidad = cantidad;

    uint32_t size = sizeof(t_pedido_read);
    void* buffer = malloc(size);
    memcpy(buffer, &pedido, size);

    uint32_t op_code = READ;
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);
    send(conexionMemoria, &size, sizeof(uint32_t), 0);
    send(conexionMemoria, buffer, size, 0);

    free(buffer);

    // 🟢 Esperamos la respuesta desde Memoria
    uint32_t tamanio_dato;
    if (recv(conexionMemoria, &tamanio_dato, sizeof(uint32_t), 0) <= 0) {
        log_error(loggerCpu, "Error al recibir tamaño del dato leído.");
        return;
    }

    char* contenido = malloc(tamanio_dato);
    if (recv(conexionMemoria, contenido, tamanio_dato, 0) <= 0) {
        log_error(loggerCpu, "Error al recibir contenido leído.");
        free(contenido);
        return;
    }

    // 🔵 Logueamos el resultado del READ
    log_info(loggerCpu, "PID %d - READ %d bytes desde dirección lógica %d → Contenido: '%s'",
             pid, cantidad, direccion_logica, contenido);

    free(contenido);
}

void realizar_write_en_memoria(int pid, int direccion_logica, const char* valor) {
    uint32_t valor_len = strlen(valor) + 1;

    // armamos el paquete: pid + direccion + tamaño + valor
    uint32_t size = sizeof(int) * 2 + sizeof(uint32_t) + valor_len;
    void* buffer = malloc(size);
    int offset = 0;

    uint32_t op_code = WRITE;
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);

    memcpy(buffer + offset, &pid, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &direccion_logica, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &valor_len, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(buffer + offset, valor, valor_len);

    send(conexionMemoria, &size, sizeof(uint32_t), 0);
    send(conexionMemoria, buffer, size, 0);

    free(buffer);

    log_info(loggerCpu, "PID %d - WRITE %s en dirección %d", pid, valor, direccion_logica);
}

bool check_interrupt() {
    uint32_t cod_op;
    int resultado = recv(conexionKernelInterrupt, &cod_op, sizeof(uint32_t), MSG_DONTWAIT); // no bloquea

    if (resultado > 0 && cod_op == 100) { // 100: código de interrupción (definilo)
        log_info(loggerCpu, "Interrupción recibida desde Kernel.");
        return true;
    }

    return false;
}
