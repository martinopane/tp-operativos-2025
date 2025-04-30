#include <utils/hello.h>
#include "main.h"
#define ver "v1.0"
#define PEDIR_INSTRUCCION 1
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
        uint32_t cod_op;
        if (recv(cliente_fd, &cod_op, sizeof(uint32_t), 0) <= 0) {
            log_error(log, "Fallo al recibir código de operación. Cerrando hilo.");
            break;
        }

        switch (cod_op) {
            case PEDIR_INSTRUCCION: {
                // 1. Recibir tamaño del stream
                uint32_t size;
                if (recv(cliente_fd, &size, sizeof(uint32_t), 0) <= 0) {
                    log_error(log, "Fallo al recibir tamaño. Cerrando hilo.");
                    break;
                }

                // 2. Recibir el stream completo
                void* buffer = malloc(size);
                if (recv(cliente_fd, buffer, size, 0) <= 0) {
                    log_error(log, "Fallo al recibir contenido del paquete. Cerrando hilo.");
                    free(buffer);
                    break;
                }

                // 3. Deserializar
                t_pedido_instruccion pedido;
                memcpy(&pedido, buffer, sizeof(t_pedido_instruccion));
                free(buffer);

                log_info(log, "Pedido de instrucción de CPU: PID=%d PC=%d", pedido.pid, pedido.program_counter);

                // 4. Obtener instrucción simulada
                char* instruccion = obtener_instruccion_mock(pedido.pid, pedido.program_counter);

                // 5. Enviar respuesta (instrucción serializada)
                uint32_t tam_instr = strlen(instruccion) + 1;
                send(cliente_fd, &tam_instr, sizeof(uint32_t), 0);
                send(cliente_fd, instruccion, tam_instr, 0);
                free(instruccion);

                break;
            }

            default:
                log_warning(log, "Código de operación no reconocido: %d", cod_op);
                break;
        }
    }

    close(cliente_fd);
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

void* atender_kernel(void* args) {
    datos_atender_cliente* cliente = (datos_atender_cliente*) args;
    t_log *log = cliente->logger;
    int cliente_fd = cliente->cliente_fd;
    char* version = cliente->version;

    free(cliente);

    log_info(log, "Atendiendo Kernel en hilo (FD: %d)", cliente_fd);

    handshake* saludo = recibirHandshake(cliente_fd, version);
    if (saludo == NULL) {
        log_info(log, "Error en handshake de Kernel, cerrando hilo");
        close(cliente_fd);
        return NULL;
    }

    log_info(log, "Kernel conectado: %s (%s)", saludo->identificador, saludo->conexionType);

    // A futuro: aquí iría la lógica para leer peticiones de Kernel (READ, WRITE, etc)

    while (1) {
        uint32_t cod_op;
        if (recv(cliente_fd, &cod_op, sizeof(uint32_t), 0) <= 0) {
            log_error(log, "Kernel se desconectó. Cerrando hilo.");
            break;
        }

        log_info(log, "Operación desde Kernel (por implementar): código %d", cod_op);

        // En próximos checkpoints: leer tamaño, buffer, deserializar y actuar
    }

    close(cliente_fd);
    return NULL;
}