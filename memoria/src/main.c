#include <utils/hello.h>
#define ver "v1.0"

int main(void) {
    
    t_log* loggerMemoria;

    loggerMemoria = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);

    t_config* configMemoria = iniciar_config("memoria.config");

    // Leer puertos distintos del config
    char* puerto_cpu = config_get_string_value(configMemoria, "PUERTO_CPU");
    char* puerto_kernel = config_get_string_value(configMemoria, "PUERTO_KERNEL");

    int server_cpu = iniciar_servidor(puerto_cpu, loggerMemoria);
    int server_kernel = iniciar_servidor(puerto_kernel, loggerMemoria);

    log_info(loggerMemoria, "Memoria lista para recibir CPUs y Kernel");

    pthread_t hilo_cpu, hilo_kernel;

    pthread_create(&hilo_cpu, NULL, atender_cpu, server_cpu);
    pthread_create(&hilo_kernel, NULL, atender_kernel, server_kernel);

    pthread_join(hilo_cpu, NULL);
    pthread_join(hilo_kernel, NULL);

    // liberar config, logger, etc
    return EXIT_SUCCESS;
}



void* atender_cpu(void* args) {
    datos_atender_cliente* cliente = (datos_atender_cliente*) args;
    t_log* log = cliente->logger;
    int cliente_fd = cliente->cliente_fd;
    char* version = cliente->version;

    free(cliente);

    log_info(log, "Atendiendo CPU en hilo (FD: %d)", cliente_fd);

    handshake* saludo = recibirHandshake(cliente_fd, version);
    if (saludo == NULL) {
        log_info(log, "Error en handshake de CPU, cerrando hilo");
        close(cliente_fd);
        return NULL;
    }

    log_info(log, "CPU conectada: %s (%s)", saludo->identificador, saludo->conexionType);

    while (1) {
        op_code cod_op = recibir_operacion(cliente_fd);

        switch (cod_op) {
            case PEDIR_INSTRUCCION: {
                t_paquete* paquete = recibir_paquete(cliente_fd);

                if (paquete == NULL) {
                    log_error(log, "Error recibiendo paquete de CPU. Cerrando hilo.");
                    close(cliente_fd);
                    return NULL;
                }

                t_pedido_instruccion pedido;
                memcpy(&pedido, paquete->buffer->stream, sizeof(t_pedido_instruccion));
                eliminar_paquete(paquete);

                log_info(log, "Pedido de instrucción de CPU: PID=%d PC=%d", pedido.pid, pedido.program_counter);

                // Obtener instrucción simulada
                char* instruccion = obtener_instruccion_mock(pedido.pid, pedido.program_counter);

                enviar_mensaje(instruccion, cliente_fd);

                free(instruccion);

                break;
            }

            case -1:
                log_error(log, "La CPU (FD: %d) se desconectó. Cerrando hilo.", cliente_fd);
                close(cliente_fd);
                return NULL;

            default:
                log_warning(log, "Operación desconocida de CPU.");
                break;
        }
    }

    return NULL;
}

char* obtener_instruccion_mock(int pid, int pc) {

    switch (pc) {
        case 0:
            return strdup("NOOP");
        case 1:
            return strdup("NOOP");
        case 2:
            return strdup("IO 2000"); // 2000 ms de IO
        case 3:
            return strdup("INIT_PROC proceso1 256"); // Crear un proceso ficticio
        case 4:
            return strdup("DUMP_MEMORY"); // Pedido de volcado de memoria
        case 5:
            return strdup("GOTO 2"); // Salta hacia PC=2
        case 6:
            return strdup("READ 0 20"); // Leer 20 bytes desde dirección 0
        case 7:
            return strdup("WRITE 0 TESTDATA"); // Escribir "TESTDATA" en dirección 0
        case 8:
            return strdup("EXIT"); // Finaliza el proceso
        default:
            return strdup("EXIT"); // Si no reconozco, terminar
    }
}
