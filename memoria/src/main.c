#include <utils/hello.h>
#include "main.h"
#define ver "v1.0"
#define PEDIR_INSTRUCCION 1
#define READ 2
#define WRITE 3
t_log* loggerMemoria = NULL;
int pid_counter = 1;

int main(void) {
    loggerMemoria = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);
    
    

    t_config* configMemoria = iniciar_config("/home/utnso/tp-2025-1c-Mac-nnifico/memoria/memoria.config");
    char* puerto_cpu = config_get_string_value(configMemoria, "PUERTO_CPU");
    char* puerto_kernel = config_get_string_value(configMemoria, "PUERTO_KERNEL");

    int server_cpu = iniciar_servidor(puerto_cpu, loggerMemoria);
    
    int server_kernel = iniciar_servidor(puerto_kernel, loggerMemoria);


    pthread_t hilo_escucha_cpu, hilo_escucha_kernel;

    datos_escucha_servidor* datos_cpu = malloc(sizeof(datos_escucha_servidor));
    datos_cpu->server_fd = server_cpu;
    datos_cpu->version = strdup(ver);
    datos_cpu->tipo_modulo = strdup("CPU"); // nuevo

    datos_escucha_servidor* datos_kernel = malloc(sizeof(datos_escucha_servidor));
    datos_kernel->server_fd = server_kernel;
    datos_kernel->version = strdup(ver);
    datos_kernel->tipo_modulo = strdup("KERNEL"); // nuevo

    pthread_create(&hilo_escucha_cpu, NULL, aceptar_conexiones_wrapper, datos_cpu);
    pthread_create(&hilo_escucha_kernel, NULL, aceptar_conexiones_wrapper, datos_kernel);

    pthread_join(hilo_escucha_cpu, NULL);
    pthread_join(hilo_escucha_kernel, NULL);

    config_destroy(configMemoria);
    log_destroy(loggerMemoria);  // ✅ Recién después de que terminan todos los hilos

    return EXIT_SUCCESS;
}


void* atender_cpu(void* args) {

    datos_atender_cliente* cliente = (datos_atender_cliente*) args;
    int cliente_fd = cliente->cliente_fd;
    char* version = cliente->version;

    if (loggerMemoria == NULL) {
    printf("❌ loggerMemoria es NULL en atender_cpu\n");
    close(cliente_fd);
    return NULL;
    }
    free(cliente);

    log_info(loggerMemoria, "Atendiendo CPU en hilo (FD: %d)", cliente_fd);


    while (1) {
        uint32_t cod_op;
        if (recv(cliente_fd, &cod_op, sizeof(uint32_t), 0) <= 0) {
            log_error(loggerMemoria, "Fallo al recibir código de operación.");
            break;
        }

        switch (cod_op) {
            case PEDIR_INSTRUCCION: {
                uint32_t size;
                if (recv(cliente_fd, &size, sizeof(uint32_t), 0) <= 0) break;

                void* buffer = malloc(size);
                if (recv(cliente_fd, buffer, size, 0) <= 0) {
                    free(buffer);
                    break;
                }

                t_pedido_instruccion pedido;
                memcpy(&pedido, buffer, sizeof(t_pedido_instruccion));
                free(buffer);

                log_info(loggerMemoria, "PEDIDO: PID=%d PC=%d", pedido.pid, pedido.program_counter);

                char* instruccion = obtener_instruccion_mock(pedido.pid, pedido.program_counter);

                uint32_t tam = strlen(instruccion) + 1;
                send(cliente_fd, &tam, sizeof(uint32_t), 0);
                send(cliente_fd, instruccion, tam, 0);
                free(instruccion);
                break;
            }

            case READ: {
                uint32_t size;
                if (recv(cliente_fd, &size, sizeof(uint32_t), 0) <= 0) break;

                void* buffer = malloc(size);
                if (recv(cliente_fd, buffer, size, 0) <= 0) {
                    free(buffer);
                    break;
                }

                t_pedido_read pedido;
                memcpy(&pedido, buffer, sizeof(t_pedido_read));
                free(buffer);

                log_info(loggerMemoria, "READ recibido - PID: %d, Dirección: %d, Cantidad: %d",
                        pedido.pid, pedido.direccion_logica, pedido.cantidad);

                // Simulación de lectura (devuelve datos falsos)
                char* datos = strdup("DATOS_FAKE");
                uint32_t tam = strlen(datos) + 1;
                send(cliente_fd, &tam, sizeof(uint32_t), 0);
                send(cliente_fd, datos, tam, 0);
                free(datos);
                break;
            }
            case WRITE: {
                uint32_t size;
                if (recv(cliente_fd, &size, sizeof(uint32_t), 0) <= 0) break;

                void* buffer = malloc(size);
                if (recv(cliente_fd, buffer, size, 0) <= 0) {
                    free(buffer);
                    break;
                }

                int offset = 0;
                int pid, direccion;
                uint32_t longitud;

                memcpy(&pid, buffer + offset, sizeof(int));
                offset += sizeof(int);

                memcpy(&direccion, buffer + offset, sizeof(int));
                offset += sizeof(int);

                memcpy(&longitud, buffer + offset, sizeof(uint32_t));
                offset += sizeof(uint32_t);

                char* valor = malloc(longitud);
                memcpy(valor, buffer + offset, longitud);

                log_info(loggerMemoria, "WRITE recibido - PID: %d, Dirección: %d, Valor: %s", pid, direccion, valor);

                // A futuro: almacenar en estructura de memoria real
                free(buffer);
                free(valor);
                break;
            }

            default:
                log_warning(loggerMemoria, "Código desconocido: %d", cod_op);
                break;
        }
    }

    int cliente_fd = cliente->cliente_fd;
    close(cliente_fd);
    return NULL;
}

void* atender_kernel(void* args) {
    datos_atender_cliente* cliente = (datos_atender_cliente*) args;
    int cliente_fd = cliente->cliente_fd;
    char* version = cliente->version;
    free(cliente);

    if (loggerMemoria == NULL) {
        printf("❌ loggerMemoria es NULL en atender_kernel\n");
        close(cliente_fd);
        return NULL;
    }

    log_info(loggerMemoria, "Atendiendo Kernel en hilo (FD: %d)", cliente_fd);

    // Handshake inicial
    handshake* saludo = recibirHandshake(cliente_fd, version);
    if (saludo == NULL) {
        log_info(loggerMemoria, "Error en handshake de Kernel");
        close(cliente_fd);
        return NULL;
    }

    log_info(loggerMemoria, "Kernel conectado - Tipo: %s", saludo->conexionType);

    // Ahora diferenciás por tipo de conexión

    if (strcmp(saludo->conexionType, "Bidireccional") == 0) {
    // Recibir tamaño del proceso
    uint32_t size;
    if (recv(cliente_fd, &size, sizeof(uint32_t), 0) <= 0) {
        log_error(loggerMemoria, "Error al recibir size del Proceso");
        close(cliente_fd);
        return NULL;
    }

    void* buffer = malloc(size);
    if (recv(cliente_fd, buffer, size, 0) <= 0) {
        log_error(loggerMemoria, "Error al recibir el Proceso serializado");
        free(buffer);
        close(cliente_fd);
        return NULL;
    }

    Proceso* proceso = deserializar_proceso(buffer);
    log_info(loggerMemoria, "Proceso recibido - Path: %s, Tamaño: %ld", proceso->path, proceso->tamanio);
    free(buffer);

    int pid_asignado = 0;
    pid_asignado = pid_counter;
    pid_counter++;

    // TODO: Guardar el proceso en una tabla por PID
    log_info(loggerMemoria, "Se asignó PID %d al nuevo proceso", pid_asignado);
    // Chequear si hay espacio
    // if (hay_espacio_en_memoria(proceso->tamanio)) {

    //     pid_asignado = pid_counter;
    //     pid_counter++;

    //     // TODO: Guardar el proceso en una tabla por PID
    //     log_info(loggerMemoria, "Se asignó PID %d al nuevo proceso", pid_asignado);
    // } else {
    //     log_info(loggerMemoria, "No hay espacio suficiente para el proceso. Se devuelve PID 0.");
    // }

    send(cliente_fd, &pid_asignado, sizeof(int), 0);

    destruir_proceso(proceso);
}
    
    else if (strcmp(saludo->conexionType, "Emisor") == 0) {
        int pid;
        if (recv(cliente_fd, &pid, sizeof(int), 0) <= 0) {
            log_error(loggerMemoria, "Error al recibir PID a liberar");
            close(cliente_fd);
            return NULL;
        }

        log_info(loggerMemoria, "Liberar proceso solicitado - PID: %d", pid);
        // liberar_memoria(pid);
        // TODO: eliminar entrada de ese PID de tus estructuras
    } 
    
    else {
        log_warning(loggerMemoria, "Tipo de conexión no reconocida: %s", saludo->conexionType);
    }

    free(saludo);
    close(cliente_fd);
    return NULL;
}
void aceptar_conexiones(int server_fd, char* version) {
    while (1) {
        int cliente_fd = accept(server_fd, NULL, NULL);
        if (cliente_fd < 0) {
            log_error(loggerMemoria, "Error al aceptar conexión");
            continue;
        }

        handshake* hs = recibirHandshake(cliente_fd, version);
        if (hs == NULL) {
            log_error(loggerMemoria, "Handshake fallido en FD %d", cliente_fd);
            close(cliente_fd);
            continue;
        }

        log_info(loggerMemoria, "Conexión recibida: %s (%s)", hs->identificador, hs->conexionType);

        datos_atender_cliente* datos = malloc(sizeof(datos_atender_cliente));
        datos->cliente_fd = cliente_fd;
        datos->version = strdup(version);

        pthread_t hilo;
        if (strcmp(hs->identificador, "CPU") == 0) {
            pthread_create(&hilo, NULL, atender_cpu, datos);
        } else if (strcmp(hs->identificador, "KERNEL") == 0) {
            pthread_create(&hilo, NULL, atender_kernel, datos);
        } else {
            log_warning(loggerMemoria, "Tipo de conexión desconocido: %s", hs->identificador);
            close(cliente_fd);
            free(datos);
            free(hs);
            continue;
        }

        pthread_detach(hilo);
        free(hs);
    }
}

void* aceptar_conexiones_wrapper(void* args) {
    datos_escucha_servidor* datos = (datos_escucha_servidor*) args;

    log_info(loggerMemoria, "Esperando conexiones entrantes desde %s...", datos->tipo_modulo);

    aceptar_conexiones(datos->server_fd, datos->version);
    
    free(datos->version);
    free(datos->tipo_modulo); // también liberamos el nuevo campo
    free(datos);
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


