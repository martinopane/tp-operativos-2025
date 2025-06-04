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
        int pid;
        int pc;

        if (recv(conexionKernelDispatch, &pid, sizeof(int), 0) <= 0) {
            log_error(loggerCpu, "Fallo al recibir PID.");
            break;
        }

        if (recv(conexionKernelDispatch, &pc, sizeof(int), 0) <= 0) {
            log_error(loggerCpu, "Fallo al recibir PC.");
            break;
        }

        log_info(loggerCpu, "Recibí PID: %d y PC: %d", pid, pc);

        ejecutar_ciclo_instruccion(pid, pc, conexionKernelDispatch);
    }

    
    return NULL;
}


void ejecutar_ciclo_instruccion(int pid, int pc, int socket_kernel_dispatch) {
    bool terminar = false;

    while (!terminar) {
        if (check_interrupt()) {
            terminar = true;
            enviar_pid_pc_a_kernel(socket_kernel_dispatch, pid, pc, "REPLANIFICAR");
            break;
        }

        log_info(loggerCpu, "## PID: %d - FETCH - PC: %d", pid, pc);

        char* instruccion = pedir_instruccion_a_memoria(pid, pc);
        log_info(loggerCpu, "## PID: %d - Ejecutando: %s", pid, instruccion);

        if (strncmp(instruccion, "NOOP", 4) == 0) {
            usleep(1000 * 1000);
        } 
        else if (strncmp(instruccion, "EXIT", 4) == 0) {
            terminar = true;
            enviar_pid_pc_a_kernel(socket_kernel_dispatch, pid, pc, "EXIT");
        } 
        else if (strncmp(instruccion, "IO", 2) == 0) {
            terminar = true;
            enviar_pid_pc_a_kernel(socket_kernel_dispatch, pid, pc, "IO");
        } 
        else if (strncmp(instruccion, "GOTO", 4) == 0) {
            sscanf(instruccion + 5, "%d", &pc); // cambia PC directamente
        } 
        else if (strncmp(instruccion, "INIT_PROC", 9) == 0) {
            terminar = true;
            enviar_pid_pc_a_kernel(socket_kernel_dispatch, pid, pc, "INIT_PROC");
        } 
        else if (strncmp(instruccion, "DUMP_MEMORY", 11) == 0) {
            terminar = true;
            enviar_pid_pc_a_kernel(socket_kernel_dispatch, pid, pc, "DUMP_MEMORY");
        } 
        else if (strncmp(instruccion, "READ", 4) == 0) {
            int dir, cant;
            sscanf(instruccion + 5, "%d %d", &dir, &cant);
            realizar_read_en_memoria(pid, dir, cant);
        } 
        else if (strncmp(instruccion, "WRITE", 5) == 0) {
            int dir;
            char valor[64];
            sscanf(instruccion + 6, "%d %s", &dir, valor);
            realizar_write_en_memoria(pid, dir, valor);
        }

        if (!terminar && strncmp(instruccion, "GOTO", 4) != 0) {
            pc++;
        }

        free(instruccion);
    }
}

void enviar_pid_pc_motivo(int socket, int pid, int pc, const char* motivo) {
    char buffer[28];
    int offset = 0;

    memcpy(buffer + offset, &pid, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &pc, sizeof(int));
    offset += sizeof(int);

    memset(buffer + offset, 0, 20); 
    strncpy(buffer + offset, motivo, 19); 

    send(socket, buffer, sizeof(buffer), 0);
}

void realizar_write_en_memoria(int pid, int direccion_logica, const char* valor) {
    uint32_t valor_len = strlen(valor) + 1;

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

    log_info(loggerCpu, "PID %d - WRITE '%s' en dirección %d", pid, valor, direccion_logica);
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

    // Esperar respuesta de Memoria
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

    log_info(loggerCpu, "PID %d - READ %d bytes desde dirección lógica %d → Contenido: '%s'",
             pid, cantidad, direccion_logica, contenido);

    free(contenido);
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
