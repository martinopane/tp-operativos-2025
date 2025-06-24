#define ver "v1.0"

#include "main.h"
#define TRADUCIR_PAGINA 50
#define PEDIR_INSTRUCCION 1
int conexionMemoria;
int conexionKernelDispatch;
int conexionKernelInterrupt;
t_log* loggerCpu;
int tam_pagina = 4096;
t_list* tlb;
int entradas_tlb;
char* algoritmo_reemplazo;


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
            enviar_pid_pc_motivo(socket_kernel_dispatch, pid, pc, "REPLANIFICAR");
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
            enviar_pid_pc_motivo(socket_kernel_dispatch, pid, pc, "EXIT");
            eliminar_entradas_tlb_de_pid(pid);
        } 
        else if (strncmp(instruccion, "IO", 2) == 0) {
            terminar = true;
            manejar_syscall_io(socket_kernel_dispatch, pid, pc, instruccion);
        } 
        else if (strncmp(instruccion, "GOTO", 4) == 0) {
            sscanf(instruccion + 5, "%d", &pc); // cambia PC directamente
        } 
        else if (strncmp(instruccion, "INIT_PROC", 9) == 0) {
            terminar = true;
            manejar_syscall_init_proc(socket_kernel_dispatch, pid, pc, instruccion);
        } 
        else if (strncmp(instruccion, "DUMP_MEMORY", 11) == 0) {
            terminar = true;
            enviar_pid_pc_motivo(socket_kernel_dispatch, pid, pc, "DUMP_MEMORY");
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

            int direccion_fisica = traducir_direccion_logica_cpu(pid, direccion_logica);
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

    memcpy(buffer + offset, &pid, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &pc, sizeof(int));
    offset += sizeof(int);

    memset(buffer + offset, 0, 20); 
    strncpy(buffer + offset, motivo, 19); 

    send(socket, buffer, sizeof(buffer), 0);
}

void realizar_write_en_memoria(int pid, int direccion_fisica, const char* valor) {
    uint32_t valor_len = strlen(valor) + 1;

    uint32_t size = sizeof(int) * 2 + sizeof(uint32_t) + valor_len;
    void* buffer = malloc(size);
    int offset = 0;

    uint32_t op_code = WRITE;
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);

    memcpy(buffer + offset, &pid, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &direccion_fisica, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &valor_len, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(buffer + offset, valor, valor_len);

    send(conexionMemoria, &size, sizeof(uint32_t), 0);
    send(conexionMemoria, buffer, size, 0);

    free(buffer);

    log_info(loggerCpu, "PID %d - WRITE '%s' en dirección %d", pid, valor, direccion_fisica);
}

void realizar_read_en_memoria(int pid, int direccion_fisica, int cantidad) {
    t_pedido_read pedido;
    pedido.pid = pid;
    pedido.direccion_fisica = direccion_fisica;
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
             pid, cantidad, direccion_fisica, contenido);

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
    int tamanio;

    if (sscanf(instruccion, "INIT_PROC %s %d", archivo, &tamanio) != 2) {
        log_error(loggerCpu, "Instrucción INIT_PROC inválida: %s", instruccion);
        return;
    }

    enviar_pid_pc_motivo(socket_kernel_dispatch, pid, pc, "INIT_PROC");

    uint32_t len = strlen(archivo) + 1;
    send(socket_kernel_dispatch, &len, sizeof(uint32_t), 0);           
    send(socket_kernel_dispatch, archivo, len, 0);                     
    send(socket_kernel_dispatch, &tamanio, sizeof(int), 0);            
}

void inicializar_tlb(t_config* config) {
    entradas_tlb = config_get_int_value(config, "ENTRADAS_TLB");
    algoritmo_reemplazo = strdup(config_get_string_value(config, "REEMPLAZO_TLB")); // "FIFO" o "LRU"

    if (entradas_tlb > 0) {
        tlb = list_create();
        log_info(loggerCpu, "TLB habilitada - Entradas: %d - Algoritmo: %s", entradas_tlb, algoritmo_reemplazo);
    } else {
        tlb = NULL;
        log_info(loggerCpu, "TLB deshabilitada.");
    }
}

int consultar_tlb(int pid, int pagina) {
    if (tlb == NULL) return -1;  // TLB deshabilitada

    for (int i = 0; i < list_size(tlb); i++) {
        entrada_tlb* entrada = list_get(tlb, i);
        if (entrada->pid == pid && entrada->pagina == pagina) {
            log_info(loggerCpu, "TLB HIT - PID: %d - Página: %d → Marco: %d", pid, pagina, entrada->marco);

            if (strcmp(algoritmo_reemplazo, "LRU") == 0) {
                entrada->timestamp = obtener_timestamp(); // ✅ actualiza timestamp real
            }

            return entrada->marco;
        }
    }

    log_info(loggerCpu, "TLB MISS - PID: %d - Página: %d", pid, pagina);
    return -1;  // MISS
}

int obtener_frame(int pid, int pagina) {
    // Primero consultamos a Memoria
    uint32_t op_code = TRADUCIR_PAGINA;  // Definí este código, por ejemplo: #define TRADUCIR_PAGINA 50

    // Enviamos op_code
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);

    // Enviamos PID y página
    send(conexionMemoria, &pid, sizeof(int), 0);
    send(conexionMemoria, &pagina, sizeof(int), 0);

    // Recibimos el frame
    int frame;
    if (recv(conexionMemoria, &frame, sizeof(int), 0) <= 0) {
        log_error(loggerCpu, "Fallo al recibir frame desde Memoria");
        return -1;
    }

    log_info(loggerCpu, "PID %d - Página %d traducida por Memoria → Frame %d", pid, pagina, frame);

    // Si la TLB está habilitada (cant_entradas_tlb > 0)
    if (entradas_tlb > 0) {
        agregar_a_tlb(pid, pagina, frame);  // ya implementada antes
    }

    return frame;
}

void agregar_a_tlb(int pid, int pagina, int marco) {
    if (tlb == NULL) return;

    entrada_tlb* nueva = malloc(sizeof(entrada_tlb));
    nueva->pid = pid;
    nueva->pagina = pagina;
    nueva->marco = marco;
    nueva->timestamp = obtener_timestamp();

    if (list_size(tlb) < entradas_tlb) {
        list_add(tlb, nueva);
    } else {
        int indice_victima = 0;

        if (strcmp(algoritmo_reemplazo, "FIFO") == 0) {
            indice_victima = 0;
        } else if (strcmp(algoritmo_reemplazo, "LRU") == 0) {
            uint64_t menor = ((entrada_tlb*)list_get(tlb, 0))->timestamp;
            for (int i = 1; i < list_size(tlb); i++) {
                entrada_tlb* e = list_get(tlb, i);
                if (e->timestamp < menor) {
                    menor = e->timestamp;
                    indice_victima = i;
                }
            }
        }

        entrada_tlb* victima = list_remove(tlb, indice_victima);
        free(victima);
        list_add(tlb, nueva);
    }

    log_info(loggerCpu, "TLB AGREGAR - PID: %d - Página: %d - Marco: %d", pid, pagina, marco);
}
void eliminar_entradas_tlb_de_pid(int pid) {
    if (tlb == NULL) return;

    for (int i = 0; i < list_size(tlb);) {
        entrada_tlb* entrada = list_get(tlb, i);
        if (entrada->pid == pid) {
            entrada_tlb* victima = list_remove(tlb, i);
            free(victima);
            log_info(loggerCpu, "TLB LIMPIAR - Entrada eliminada para PID: %d", pid);
        } else {
            i++; // solo incrementamos si no eliminamos
        }
    }
}

void vaciar_tlb() {
    if (tlb == NULL) return;

    list_destroy_and_destroy_elements(tlb, free);
    tlb = list_create();
    log_info(loggerCpu, "TLB vaciada completamente");
}

int traducir_direccion_logica_cpu(int pid, int direccion_logica) {
    int offset = direccion_logica % tam_pagina;
    int pagina = direccion_logica / tam_pagina;

    log_info(loggerCpu, "PID %d - Traducción lógica: Dirección %d → Página %d, Offset %d", 
             pid, direccion_logica, pagina, offset);

    int marco = consultar_tlb(pid, pagina);

    if (marco == -1) {
        // TLB Miss: se consulta a Memoria
        marco = obtener_frame(pid, pagina);  // función que ya tenés implementada
        if (marco == -1) {
            log_error(loggerCpu, "Falló traducción en Memoria para PID %d, página %d", pid, pagina);
            return -1;
        }
    }

    int direccion_fisica = marco * tam_pagina + offset;
    log_info(loggerCpu, "PID %d - Dirección física resultante: %d", pid, direccion_fisica);

    return direccion_fisica;
}

uint64_t obtener_timestamp() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000 + tv.tv_usec; // microsegundos
}