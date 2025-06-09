#include <utils/hello.h>
#include "main.h"
#define ver "v1.0"
#define PEDIR_INSTRUCCION 1
#define READ 2
#define WRITE 3
t_log* loggerMemoria = NULL;
int pid_counter = 1;
bool* paginas_ocupadas;
int tam_memoria;
int tam_pagina;
int cant_paginas;
t_dictionary* tablaProcesos;

int main(void) {
    loggerMemoria = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);
  


    t_config* configMemoria = iniciar_config("/home/utnso/tp-2025-1c-Mac-nnifico/memoria/memoria.config");
    char* puerto_escucha = config_get_string_value(configMemoria, "PUERTO_ESCUCHA");
    int server_fd = iniciar_servidor(puerto_escucha, loggerMemoria);

    tablaProcesos = dictionary_create();

   
    char* memoria;
  

   
    tam_memoria = config_get_int_value(configMemoria, "TAM_MEMORIA");
    tam_pagina = config_get_int_value(configMemoria, "TAM_PAGINA");

    cant_paginas = tam_memoria / tam_pagina;
    memoria = malloc(tam_memoria);
    paginas_ocupadas = calloc(cant_paginas, sizeof(bool)); // todas libres inicialmente



    pthread_t hilo_escucha;
    datos_escucha_servidor*datos = malloc(sizeof(datos_escucha_servidor));
    datos->server_fd = server_fd;
    datos->version = strdup(ver);
    datos->tipo_modulo = strdup("GENERAL");

    pthread_create(&hilo_escucha, NULL, aceptar_conexiones_wrapper, datos);
    pthread_join(hilo_escucha, NULL);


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
    handshake* saludo = cliente->saludo; 
    free(cliente);

    if (loggerMemoria == NULL) {
        printf("❌ loggerMemoria es NULL en atender_kernel\n");
        close(cliente_fd);
        return NULL;
    }

    log_info(loggerMemoria, "Atendiendo Kernel en hilo (FD: %d)", cliente_fd);

    // Handshake
    
    if (saludo == NULL) {
        log_info(loggerMemoria, "Error en handshake de Kernel");
        close(cliente_fd);
        return NULL;
    }

    log_info(loggerMemoria, "Kernel conectado - Tipo: %s", saludo->conexionType);
    free(saludo);

    // ------------------------------
    // CASO 1: Proceso nuevo (bidireccional)
    if (strcmp(saludo->conexionType, "Bidireccional") == 0) {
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
        free(buffer);
        log_info(loggerMemoria, "Proceso recibido - Path: %s, Tamaño: %ld", proceso->path, proceso->tamanio);

        // Calcular páginas necesarias
        t_config* config = iniciar_config("memoria.config");
        tam_memoria = config_get_int_value(config, "TAM_MEMORIA");
        tam_pagina = config_get_int_value(config, "TAM_PAGINA");   
        cant_paginas = tam_memoria / tam_pagina;
        int paginas_necesarias = (proceso->tamanio + tam_pagina - 1) / tam_pagina;
        log_info(loggerMemoria, "Se requieren %d páginas para el proceso", paginas_necesarias);

        int pid_asignado = 0;

        if (hay_espacio_para(paginas_necesarias,cant_paginas)) {
            pid_asignado = pid_counter++;
            // ⚠️ Falta implementar: reservar páginas y guardar datos reales
            guardar_proceso(pid_asignado, proceso->path, proceso->tamanio, paginas_necesarias);
            log_info(loggerMemoria, "Se asignó PID %d", pid_asignado);

            // TODO: guardar en tabla de procesos si tenés una
        } else {
            log_warning(loggerMemoria, "No hay espacio para el proceso. Se devuelve PID 0.");
        }

        send(cliente_fd, &pid_asignado, sizeof(int), 0);
        destruir_proceso(proceso);
    }
    // ------------------------------
    // CASO 2: Liberar proceso (emisor)
    else if (strcmp(saludo->conexionType, "Emisor") == 0) {
        int pid;
        if (recv(cliente_fd, &pid, sizeof(int), 0) <= 0) {
            log_error(loggerMemoria, "Error al recibir PID a liberar");
            close(cliente_fd);
            return NULL;
        }

        log_info(loggerMemoria, "Liberar proceso solicitado - PID: %d", pid);

        liberar_memoria(pid);
    } 
    // ------------------------------
    else {
        log_warning(loggerMemoria, "Tipo de conexión no reconocida: %s", saludo->conexionType);
    }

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
        datos->saludo = hs;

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
    char* pid_key = string_itoa(pid);
    Proceso* proceso = dictionary_get(tablaProcesos, pid_key);
    free(pid_key);

    if (proceso == NULL) {
        log_warning(loggerMemoria, "PID %d no encontrado en la tabla de procesos", pid);
        return strdup("EXIT");
    }

    FILE* archivo = fopen(proceso->path, "r");
    if (archivo == NULL) {
        log_error(loggerMemoria, "No se pudo abrir el archivo: %s", proceso->path);
        return strdup("EXIT");
    }

    char* linea = NULL;
    size_t len = 0;
    ssize_t read;
    int linea_actual = 0;

    while ((read = getline(&linea, &len, archivo)) != -1) {
        if (linea_actual == pc) {
            // Limpiar salto de línea si lo hubiera
            string_trim_right(linea);
            fclose(archivo);
            return linea; // ¡No free! la retorna
        }
        linea_actual++;
    }

    fclose(archivo);
    if (linea != NULL) free(linea);

    log_warning(loggerMemoria, "No hay línea %d en el archivo %s", pc, proceso->path);
    return strdup("EXIT");
}
void liberar_memoria(int pid) {
    char* pid_key = string_itoa(pid);
    Proceso* proceso = dictionary_remove(tablaProcesos, pid_key);

    if (proceso != NULL) {
        destruir_proceso(proceso);
        log_info(loggerMemoria, "Proceso con PID %d eliminado de memoria", pid);
    } else {
        log_warning(loggerMemoria, "PID %d no encontrado en memoria", pid);
    }

    free(pid_key);
}

bool hay_espacio_para(int paginas_necesarias,int cant_paginas) {
    int libres = 0;

    for (int i = 0; i < cant_paginas; i++) {
        if (!paginas_ocupadas[i]) {
            libres++;
        }

        if (libres >= paginas_necesarias) {
            return true;
        }
    }

    return false;
}

void guardar_proceso(int pid, char* path_archivo, int tamanio, int paginas_necesarias) {

    // Reservamos marcos disponibles
    t_list* paginas_asignadas = list_create();

    for (int i = 0; i < cant_paginas && paginas_necesarias > 0; i++) {
        if (!paginas_ocupadas[i]) {
            paginas_ocupadas[i] = true;

            int* marco = malloc(sizeof(int));
            *marco = i;
            list_add(paginas_asignadas, marco);

            paginas_necesarias--;
        }
    }

    if (paginas_necesarias > 0) {
        // Esto no debería pasar si ya chequeaste con hay_espacio_para(), pero por las dudas
        log_error(loggerMemoria, "Error interno: no se pudieron asignar todas las páginas para PID %d", pid);
        list_destroy_and_destroy_elements(paginas_asignadas, free);
        return;
    }

    // Creamos el proceso
    Proceso* proceso = malloc(sizeof(Proceso));
    proceso->pid = pid;
    proceso->path = strdup(path_archivo); // se hace una copia del path
    proceso->tamanio = tamanio;
    proceso->paginas_asignadas = list_size(paginas_asignadas);
    proceso->paginas_ocupadas = paginas_asignadas;
    proceso->instrucciones_solicitadas = 0;

    // Guardamos en el diccionario global
    char* clave_pid = string_itoa(pid);
    dictionary_put(tablaProcesos, clave_pid, proceso);
    free(clave_pid);

    log_info(loggerMemoria, "Proceso %d guardado con %d páginas", pid, proceso->paginas_asignadas);
}

void destruir_proceso(Proceso* proceso) {
    free(proceso->path);
    list_destroy_and_destroy_elements(proceso->paginas_ocupadas, free);
    free(proceso);
}