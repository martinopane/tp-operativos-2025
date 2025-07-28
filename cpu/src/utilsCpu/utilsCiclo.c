#include "utilsCiclo.h"
#include "../main.h"


void ejecutar_ciclo_instruccion(int pid, int pc, int socket_kernel_dispatch) {
    bool terminar = false;

    while (!terminar) {
        if (check_interrupt()) {
            terminar = true;
            enviar_pid_pc_motivo(socket_kernel_dispatch, pid, pc, "REPLANIFICAR");
            break;
        }

        log_trace(loggerCpu, "## PID: %d - FETCH - Program Counter: %d", pid, pc);

        char* instruccion = pedir_instruccion_a_memoria(pid, pc);
        log_info(loggerCpu, "## PID: %d - Ejecutando: %s", pid, instruccion);

        if (strncmp(instruccion, "NOOP", 4) == 0) {
            usleep(1000 * 1000);
        } 
        else if (strncmp(instruccion, "EXIT", 4) == 0) {
            terminar = true;
            enviar_pid_pc_motivo(socket_kernel_dispatch, pid, pc, "EXIT");
            eliminar_entradas_tlb_de_pid(pid);
        } 
        else if (strncmp(instruccion, "IO", 2) == 0) {
            terminar = true;
            pc++;
            manejar_syscall_io(socket_kernel_dispatch, pid, pc, instruccion);
            eliminar_entradas_tlb_de_pid(pid);
        } 
        else if (strncmp(instruccion, "GOTO", 4) == 0) {
            sscanf(instruccion + 5, "%d", &pc); // cambia PC directamente
        } 
        else if (strncmp(instruccion, "INIT_PROC", 9) == 0) {
            terminar = true;
            pc++;
            manejar_syscall_init_proc(socket_kernel_dispatch, pid, pc, instruccion);
        } 
        else if (strncmp(instruccion, "DUMP_MEMORY", 11) == 0) {
            terminar = true;
            pc++;
            enviar_pid_pc_motivo(socket_kernel_dispatch, pid, pc, "DUMP_MEMORY");
            eliminar_entradas_tlb_de_pid(pid);
        } 
        else if (strncmp(instruccion, "READ", 4) == 0) {
            int direccion_logica, cantidad;
            sscanf(instruccion + 5, "%d %d", &direccion_logica, &cantidad);

            int direccion_fisica = traducir_direccion_logica_cpu(pid, direccion_logica);
            if (direccion_fisica == -1) {
                log_error(loggerCpu, "Error al traducir dirección en READ");
                terminar = true;
                break;
            }

            // Enviar pedido de READ con dirección física ya calculada
            realizar_read_en_memoria(pid, direccion_fisica, cantidad);
        }
        else if (strncmp(instruccion, "WRITE", 5) == 0) {
            int direccion_logica;
            char valor[64];
            sscanf(instruccion + 6, "%d %s", &direccion_logica, valor);
            log_error(loggerCpu, "Dir logica: %d", direccion_logica);
            int direccion_fisica = traducir_direccion_logica_cpu(pid, direccion_logica);
            log_error(loggerCpu, "Dir fisica: %d", direccion_fisica);
            if (direccion_fisica == -1) {
                log_error(loggerCpu, "Error al traducir dirección en WRITE");
                terminar = true;
                break;
            }

            realizar_write_en_memoria(pid, direccion_fisica, valor);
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
    printf("Valor de recvPID: %d\n", pid);
fflush(stdout);


    memcpy(buffer + offset, &pid, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &pc, sizeof(int));
    offset += sizeof(int);

    memset(buffer + offset, 0, 20); 
    strncpy(buffer + offset, motivo, 19); 

    send(socket, buffer, sizeof(buffer), 0);
}

void realizar_write_en_memoria(int pid, int direccion_fisica, const char* valor) {

    int longitud = strlen(valor);

    if (entradas_cache == 0) {
        uint32_t size = sizeof(int) * 2 + sizeof(uint32_t) + longitud;
        void* buffer = malloc(size);
        int offset = 0;

        memcpy(buffer + offset, &pid, sizeof(int));
        offset += sizeof(int);

        memcpy(buffer + offset, &direccion_fisica, sizeof(int));
        offset += sizeof(int);

        memcpy(buffer + offset, &longitud, sizeof(uint32_t));
        offset += sizeof(uint32_t);

        memcpy(buffer + offset, valor, longitud);

        op_code codigo = WRITE;
        send(conexionMemoria, &codigo, sizeof(op_code), 0);

        // Luego enviar el tamaño y el buffer real
        send(conexionMemoria, &size, sizeof(uint32_t), 0);
        send(conexionMemoria, buffer, size, 0);

        free(buffer);
    }
    else{
        escribir_en_cache(pid, direccion_fisica, valor);
    }
}

void realizar_read_en_memoria(int pid, int direccion_fisica, int cantidad) {
    int pagina = direccion_fisica / tam_pagina;
    int offset = direccion_fisica % tam_pagina;

    if (offset + cantidad > tam_pagina) {
        log_error(loggerCpu, "READ inválido: excede los límites de la página");
        return;
    }

    if (entradas_cache == 0) {
        // Le pedimos directamente a Memoria
        op_code codigo = READ;
        send(conexionMemoria, &codigo, sizeof(op_code), 0);

        uint32_t size = sizeof(int) * 3;  // pid, direccion_fisica, cantidad
        void* buffer = malloc(size);
        int offset_serial = 0;

        memcpy(buffer + offset_serial, &pid, sizeof(int));
        offset_serial += sizeof(int);

        memcpy(buffer + offset_serial, &direccion_fisica, sizeof(int));
        offset_serial += sizeof(int);

        memcpy(buffer + offset_serial, &cantidad, sizeof(int));

        send(conexionMemoria, &size, sizeof(uint32_t), 0);
        send(conexionMemoria, buffer, size, 0);
        free(buffer);

        // Ahora recibimos primero el tamaño que nos manda Memoria
        uint32_t cantidad_recibida;
        if (recv(conexionMemoria, &cantidad_recibida, sizeof(uint32_t), MSG_WAITALL) <= 0) {
            log_error(loggerCpu, "Error al recibir tamaño de READ de Memoria");
            return;
        }

        if (cantidad_recibida != cantidad) {
            log_warning(loggerCpu, "Memoria devolvió una cantidad distinta: esperada %d, recibida %d", cantidad, cantidad_recibida);
        }

        char* resultado = malloc(cantidad_recibida + 1);
        if (recv(conexionMemoria, resultado, cantidad_recibida, MSG_WAITALL) <= 0) {
            log_error(loggerCpu, "Error al recibir datos del READ desde Memoria");
            free(resultado);
            return;
        }
        resultado[cantidad_recibida] = '\0';

        // Chequear si está vacío
        bool esta_vacio = true;
        for (int i = 0; i < cantidad_recibida; i++) {
            if (resultado[i] != '\0') {
                esta_vacio = false;
                break;
            }
        }

        if (esta_vacio) {
            log_warning(loggerCpu, "READ vacío - PID %d - Dirección Física: %d - Cantidad: %d", pid, direccion_fisica, cantidad_recibida);
        } else {
            log_trace(loggerCpu, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %.*s",
                      pid, direccion_fisica, cantidad_recibida, resultado);
        }

        free(resultado);
    } else {
        leer_desde_cache(pid, pagina, offset, cantidad, direccion_fisica);
    }
}

bool check_interrupt() {
    
    bool aviso = false;
    recv(conexionKernelInterrupt, &aviso, sizeof(bool), MSG_DONTWAIT);
    if(aviso){
        log_trace(loggerCpu, "se interrumpio el proceso");
        return true;
    }

    return false;
}
void manejar_syscall_io(int socket_kernel_dispatch, int pid, int pc, const char* instruccion) {
    char dispositivo[256];
    int tiempo;

    if (sscanf(instruccion, "IO %s %d", dispositivo, &tiempo) != 2) {
        log_error(loggerCpu, "Instrucción IO inválida: %s", instruccion);
        return;
    }

    enviar_pid_pc_motivo(socket_kernel_dispatch, pid, pc, "IO");

    uint32_t len = strlen(dispositivo) + 1;
    send(socket_kernel_dispatch, &len, sizeof(uint32_t), 0);            
    send(socket_kernel_dispatch, dispositivo, len, 0);                   
    send(socket_kernel_dispatch, &tiempo, sizeof(int), 0);             
}

void manejar_syscall_init_proc(int socket_kernel_dispatch, int pid, int pc, const char* instruccion) {
    char archivo[256];
    long tamanio;

    if (sscanf(instruccion, "INIT_PROC %s %ld", archivo, &tamanio) != 2) {
        log_error(loggerCpu, "Instrucción INIT_PROC inválida: %s", instruccion);
        return;
    }

    enviar_pid_pc_motivo(socket_kernel_dispatch, pid, pc, "INIT_PROC");

    Proceso* proc = malloc(sizeof(Proceso));
    proc -> path = strdup(archivo);
    proc -> tamanio = tamanio;
    proc -> PID = 3;

    uint32_t bytes = 0;
    void* aMandar = serializar_proceso(proc,&bytes);
    send(socket_kernel_dispatch,aMandar,bytes,0);
    free(aMandar);

    destruir_proceso(proc);  // liberás path y el struct
}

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