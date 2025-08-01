#include "main.h"



void* atender_cpu(void* args) {

    datos_atender_cliente* cliente = (datos_atender_cliente*) args;
    int cliente_fd = cliente->cliente_fd;
    char* version = cliente->version;
    handshake* saludo = cliente->saludo;

    free(cliente);  // liberás la estructura auxiliar

    if (loggerMemoria == NULL) {
        //printf("❌ loggerMemoria es NULL en atender_cpu\n");
        close(cliente_fd);
        return NULL;
    }

    if (saludo == NULL) {
        //log_error(loggerMemoria, "Handshake fallido con CPU");
        close(cliente_fd);
        return NULL;
    }

    //log_info(loggerMemoria, "CPU conectado - Tipo: %s", saludo->conexionType);
    free(saludo);  // ✅ liberar handshake ahora


    while (1) {
        uint32_t cod_op;
        ssize_t bytes_recibidos = recv(cliente_fd, &cod_op, sizeof(uint32_t), 0);
        if (bytes_recibidos == 0) {
            //log_info(loggerMemoria, "CPU cerró la conexión (FD %d)", cliente_fd);
            break;
        } else if (bytes_recibidos < 0) {
            //log_error(loggerMemoria, "Error al recibir código de operación (FD %d)", cliente_fd);
            break;
        }

        switch (cod_op) {
            case ESPERAR_PROCESO:
                //log_info(loggerMemoria, "CPU listo y esperando proceso.");
                break;
            case PEDIR_TAMANIO_PAGINA: {
                send(cliente_fd, &tam_pagina, sizeof(uint32_t), 0);
                //log_info(loggerMemoria, "Se envió a CPU el tamaño de página: %d", tam_pagina);
                break;
            }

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

                //log_info(loggerMemoria, "PEDIDO: PID=%d PC=%d", pedido.pid, pedido.program_counter);

                char* instruccion = obtener_instruccion_mock(pedido.pid, pedido.program_counter);
                //log_info(loggerMemoria, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pedido.pid, pedido.program_counter, instruccion);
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

                char* clave = string_itoa(pedido.pid);
                ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
                free(clave);

                if (!proceso) {
                    //log_error(loggerMemoria, "PID %d no encontrado", pedido.pid);
                    break;
                }

                proceso->metricas->lecturas_memoria++;

                //log_info(loggerMemoria, "READ recibido - PID: %d, Dirección física: %d, Cantidad: %d", pedido.pid, pedido.direccion_fisica, pedido.cantidad);

                char* datos = malloc(pedido.cantidad);
                memcpy(datos, memoria + pedido.direccion_fisica, pedido.cantidad);

                send(cliente_fd, &pedido.cantidad, sizeof(uint32_t), 0);
                send(cliente_fd, datos, pedido.cantidad, 0);
                //printf("Contenido leído (PID %d, Dirección %d, Cantidad %d):\n", pedido.pid, pedido.direccion_fisica, pedido.cantidad);
                //printf("%.*s\n", pedido.cantidad, datos);
                log_info(loggerMemoria, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d", pedido.pid, pedido.direccion_fisica, pedido.cantidad);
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
                int pid, direccion_fisica;
                uint32_t longitud;

                memcpy(&pid, buffer + offset, sizeof(int));
                offset += sizeof(int);

                memcpy(&direccion_fisica, buffer + offset, sizeof(int));
                offset += sizeof(int);

                memcpy(&longitud, buffer + offset, sizeof(uint32_t));
                offset += sizeof(uint32_t);

                char* valor = malloc(longitud);
                memcpy(valor, buffer + offset, longitud);
                free(buffer);

                char* clave = string_itoa(pid);
                ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
                free(clave);

                if (!proceso) {
                    //log_error(loggerMemoria, "PID %d no encontrado", pid);
                    free(valor);
                    break;
                }

                proceso->metricas->escrituras_memoria++;

                memcpy(memoria + direccion_fisica, valor, longitud);
                //printf("## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d - Valor: %.*s\n",pid, direccion_fisica, longitud, longitud, valor);
                //log_info(loggerMemoria, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d", pid, direccion_fisica, longitud);

                free(valor);
                break;
            }
            case TRADUCIR_PAGINA: {
                int pid, pagina;

                if (recv(cliente_fd, &pid, sizeof(int), 0) <= 0) break;
                if (recv(cliente_fd, &pagina, sizeof(int), 0) <= 0) break;

                //log_info(loggerMemoria, "CPU pidió traducción: PID %d - Pagina %d", pid, pagina);


                int marco = buscar_frame_en_tablas(pid, pagina);
                //log_info(loggerMemoria, "el marco de la pagina es:%d", marco);
                send(cliente_fd, &marco, sizeof(int), 0);
                
                break;
            }
            case REEMPLAZAR_PAGINA: {

                // ✔️ Luego el tamaño del paquete
                uint32_t size;
                recv(cliente_fd, &size, sizeof(uint32_t), 0);

                void* buffer = malloc(size);
                recv(cliente_fd, buffer, size, 0);

                int offset = 0;

                int pid;
                memcpy(&pid, buffer + offset, sizeof(int));
                offset += sizeof(int);

                int direccion_fisica;
                memcpy(&direccion_fisica, buffer + offset, sizeof(int));
                offset += sizeof(int);

                uint32_t tamanio;
                memcpy(&tamanio, buffer + offset, sizeof(uint32_t));
                offset += sizeof(uint32_t);

                void* contenido = malloc(tamanio);
                memcpy(contenido, buffer + offset, tamanio);

                // ✔️ Escribís en memoria real
                log_error(loggerMemoria,"direccion fisica: %d", direccion_fisica);
                memcpy(memoria + direccion_fisica, contenido, tamanio);

                char* clave = string_itoa(pid);
                ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
                free(clave);

                proceso->metricas->escrituras_memoria++;


                //log_info(loggerMemoria, "PID %d - Página completa recibida en dirección física %d - Tamaño: %u", pid, direccion_fisica, tamanio);

                free(buffer);
                free(contenido);
                break;
            }
            case PEDIR_PAGINA_COMPLETA: {
                int pid = 0;
                if (recv(cliente_fd, &pid, sizeof(int), 0) <= 0) break;

                uint32_t size;
                if (recv(cliente_fd, &size, sizeof(uint32_t), 0) <= 0) break;

                if (size != sizeof(int)) {
                    //log_error(loggerMemoria, "Tamaño inválido recibido para PEDIR_PAGINA_COMPLETA");
                    break;
                }

                int direccion_fisica_base;
                if (recv(cliente_fd, &direccion_fisica_base, sizeof(int), 0) <= 0) break;

                if (direccion_fisica_base < 0 || direccion_fisica_base + tam_pagina > tam_memoria) {
                    //log_error(loggerMemoria, "Dirección física inválida: %d", direccion_fisica_base);
                    break;
                }
                char* clave = string_itoa(pid);
                ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
                free(clave);

                proceso->metricas->lecturas_memoria++;

                // Enviar tamaño de la página
                send(cliente_fd, &tam_pagina, sizeof(uint32_t), 0);

                // Enviar contenido de la página completa desde la dirección física base
                send(cliente_fd, memoria + direccion_fisica_base, tam_pagina, 0);

                //log_info(loggerMemoria, "Página completa enviada a CPU: Dirección Física Base %d", direccion_fisica_base);
                break;
            }

            default:
                //log_warning(loggerMemoria, "Código desconocido: %d", cod_op);
                break;
        }
    }

    // int cliente_fd = cliente->cliente_fd;
    close(cliente_fd);
    return NULL;
}


void* atender_kernel(void* args) {
    datos_atender_cliente* cliente = (datos_atender_cliente*) args;
    int cliente_fd = cliente->cliente_fd;
    //char* version = cliente->version;
    handshake* saludo = cliente->saludo; 
    free(cliente);

    if (loggerMemoria == NULL) {
        //printf("❌ loggerMemoria es NULL en atender_kernel\n");
        close(cliente_fd);
        return NULL;
    }

    //log_info(loggerMemoria, "Atendiendo Kernel en hilo (FD: %d)", cliente_fd);

    // Handshake
    
    if (saludo == NULL) {
        //log_info(loggerMemoria, "Error en handshake de Kernel");
        close(cliente_fd);
        return NULL;
    }

    log_info(loggerMemoria, "## Kernel Conectado - FD del socket: %d", cliente_fd);

    // ------------------------------
    // CASO 1: Proceso nuevo (bidireccional)
    if (strcmp(saludo->conexionType, "Bidireccional") == 0) {
        uint32_t size;
        if (recv(cliente_fd, &size, sizeof(uint32_t), 0) <= 0) {
            //log_error(loggerMemoria, "Error al recibir size del Proceso");
            close(cliente_fd);
            return NULL;
        }

        void* buffer = malloc(size + sizeof(int) + sizeof(long));
        if (recv(cliente_fd, buffer, size + sizeof(int) + sizeof(long), 0) <= 0) {
            //log_error(loggerMemoria, "Error al recibir el Proceso serializado");
            free(buffer);
            close(cliente_fd);
            return NULL;
        }

        Proceso* proceso = deserializar_proceso(buffer,size);
        free(buffer);
        //log_info(loggerMemoria, "Proceso creado - Path: %s, Tamaño: %ld", proceso->path, proceso->tamanio);

        // Calcular páginas necesarias
        int paginas_necesarias = (proceso->tamanio + tam_pagina - 1) / tam_pagina;


        //log_info(loggerMemoria, "Se requieren %d páginas para el proceso: %d", paginas_necesarias, proceso->PID);

       

        if (hay_espacio_para(paginas_necesarias,cant_paginas)) {
            
            
            guardar_proceso(proceso->PID, proceso->path, proceso->tamanio, paginas_necesarias);

            bool confirmacion = true;

            send(cliente_fd, &confirmacion, sizeof(bool), 0);
                    
        } else {
            //log_warning(loggerMemoria, "No hay espacio para el proceso.");

            bool confirmacion =  false;

            send(cliente_fd, &confirmacion, sizeof(bool), 0);
        }

        
        destruir_proceso(proceso);
    }
    // ------------------------------
    // CASO 2: Liberar proceso (emisor)
    else if (strcmp(saludo->conexionType, "Emisor") == 0) {
        int pid;
        if (recv(cliente_fd, &pid, sizeof(int), 0) <= 0) {
            //log_error(loggerMemoria, "Error al recibir PID a liberar");
            close(cliente_fd);
            return NULL;
        }

        //log_info(loggerMemoria, "Liberar proceso solicitado - PID: %d", pid);

        liberar_memoria(pid);
        bool ok = true;
        send(cliente_fd, &ok, sizeof(bool), 0);
    }

    // ------------------------------
    // CASO 3: Dump_Memory

    else if (strcmp(saludo->conexionType, "Dump_Memory") == 0) {
        int pid;
        if (recv(cliente_fd, &pid, sizeof(int), 0) <= 0) {
            //log_error(loggerMemoria, "Error al recibir PID para DUMP_MEMORY");
            close(cliente_fd);
            return NULL;
        }

        realizar_dump_memory(pid);

        // Podés devolver una confirmación si querés
        bool ok = true;
        send(cliente_fd, &ok, sizeof(bool), 0);
    }

    // ------------------------------
    // CASO 4: SuspenderProceso
    else if(strcmp(saludo->conexionType, "Suspender_Proceso") == 0){

        int pid;
        if (recv(cliente_fd, &pid, sizeof(int), 0) <= 0) {
            //log_error(loggerMemoria, "Error al recibir PID para Suspender");
            close(cliente_fd);
            return NULL;
        }
        char* clave = string_itoa(pid);
        ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
        free(clave);
        suspension_de_proceso(proceso);
        bool ok = true;
        send(cliente_fd, &ok, sizeof(bool), 0);
    }

    // ------------------------------
    // CASO 5: Des Suspender Proceso
    else if(strcmp(saludo->conexionType, "DeSuspenderProceso") == 0){
        //log_trace(loggerMemoria, "ENtra al if");
        uint32_t size;
        if (recv(cliente_fd, &size, sizeof(uint32_t), 0) <= 0) {
            close(cliente_fd);
            return NULL;
        }

        void* buffer = malloc(size + sizeof(int) + sizeof(long));
        if (recv(cliente_fd, buffer, size + sizeof(int) + sizeof(long), 0) <= 0) {  
            free(buffer);
            close(cliente_fd);
            return NULL;
        }
        //log_trace(loggerMemoria, "Justo antes de deserializar proceso");
        Proceso* p = deserializar_proceso(buffer, size);
        free(buffer);

        // Calcular páginas necesarias
        int paginas_necesarias = (p->tamanio + tam_pagina - 1) / tam_pagina;
        //log_info(loggerMemoria, "Se requieren %d páginas para el proceso: %d", paginas_necesarias, p->PID);

       //printf("Estado de paginas_ocupadas antes de guardar el proceso:\n");
        //for (int i = 0; i < cant_paginas; i++) {
        //    printf("%d ", paginas_ocupadas[i]);
        //}
        //printf("\n");

        if (hay_espacio_para(paginas_necesarias,cant_paginas)) {
            
            
            char* clave = string_itoa(p->PID);
            ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
            free(clave);
            des_suspension_de_proceso(proceso);

            bool ok = true;
            send(cliente_fd, &ok, sizeof(bool),0);
            
                    
        } else {
            //log_warning(loggerMemoria, "No hay espacio para el proceso.");

            bool confirmacion =  false;

            send(cliente_fd, &confirmacion, sizeof(bool), 0);
        }

        destruir_proceso(p);
        close(cliente_fd);        
    }
    // ------------------------------
    else {
        //log_warning(loggerMemoria, "Tipo de conexión no reconocida: %s", saludo->conexionType);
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

        //log_info(loggerMemoria, "Conexión recibida: %s (%s)", hs->identificador, hs->conexionType);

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
            //log_warning(loggerMemoria, "Tipo de conexión desconocido: %s", hs->identificador);
            close(cliente_fd);
            free(datos);
            free(hs);
            continue;
        }

        pthread_detach(hilo);
    }
}

void* aceptar_conexiones_wrapper(void* args) {
    datos_escucha_servidor* datos = (datos_escucha_servidor*) args;

    //log_info(loggerMemoria, "Esperando conexiones entrantes desde %s...", datos->tipo_modulo);

    aceptar_conexiones(datos->server_fd, datos->version);
    
    free(datos->version);
    free(datos->tipo_modulo); // también liberamos el nuevo campo
    free(datos);
    return NULL;
}

char* obtener_instruccion_mock(int pid, int pc) {
    char* pid_key = string_itoa(pid);
    ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, pid_key);
    proceso->metricas->instrucciones_solicitadas++;
    free(pid_key);

    if (proceso == NULL) {
        //log_warning(loggerMemoria, "PID %d no encontrado en la tabla de procesos", pid);
        return strdup("EXIT");
    }

    FILE* archivo = fopen(proceso->path, "r");
    if (archivo == NULL) {
        //log_error(loggerMemoria, "No se pudo abrir el archivo: %s", proceso->path);
        return strdup("EXIT");
    }

    char* linea = NULL;
    size_t len = 0;
    ssize_t read;
    int linea_actual = 0;

    while ((read = getline(&linea, &len, archivo)) != -1) {
        if (linea_actual == pc) {
             fclose(archivo);

            string_trim_right(&linea);

            return linea; // ¡La retorna y el caller debe hacer free()!
        }
        linea_actual++;
    }

    fclose(archivo);
    if (linea != NULL) free(linea);

    //log_warning(loggerMemoria, "No hay línea %d en el archivo %s", pc, proceso->path);
    return strdup("EXIT");
}

void liberar_memoria(int pid) {
    char* pid_key = string_itoa(pid);
    ProcesoEnMemoria* proceso = dictionary_remove(tablaProcesos, pid_key);

    if (proceso != NULL) {
        destruir_procesoEnMemoria(proceso);
        //log_info(loggerMemoria, "Proceso con PID %d eliminado de memoria", pid);
    } else {
        //log_warning(loggerMemoria, "PID %d no encontrado en memoria", pid);
    }

    free(pid_key);
}

bool hay_espacio_para(int paginas_necesarias, int cant_paginas) {
    int libres = 0;

    for (int i = 0; i < cant_paginas; i++) {
        if (!paginas_ocupadas[i]) {
            libres++;
        }
    }

    //log_info(loggerMemoria, "Hay %d páginas libres", libres);

    return libres >= paginas_necesarias;
}

void guardar_proceso(int pid, char* path_archivo, int tamanio, int paginas_necesarias) {
    t_config* config = iniciar_config("memoria.config");
    
    config_destroy(config);

    ProcesoEnMemoria* proceso = malloc(sizeof(ProcesoEnMemoria));
    proceso->pid = pid;
    proceso->path = strdup(path_archivo);
    proceso->tamanio = tamanio;
    proceso->metricas = calloc(1, sizeof(Metricas));

    int paginas_restantes = paginas_necesarias;

    proceso->tabla_1er_nivel = crear_tabla_nivel(1, cantidad_niveles, &paginas_restantes);

    if (paginas_restantes > 0) {
        //log_error(loggerMemoria, "Faltan asignar %d", paginas_restantes);
        //log_error(loggerMemoria, "Error al asignar todas las páginas para PID %d", pid);
        destruir_procesoEnMemoria(proceso);  // Asegurate de liberar memoria correctamente
        return;
    }
    //debug_estructura_paginas(proceso);

    char* clave = string_itoa(pid);
    dictionary_put(tablaProcesos, clave, proceso);
    free(clave);
    proceso->metricas->subidas_a_memoria++;
    log_info(loggerMemoria, "Pid: %d - Proceso Creado - Tamaño %d", pid, tamanio);
}

void debug_estructura_paginas(ProcesoEnMemoria* p) {
    //log_info(loggerMemoria, "Proceso PID %d", p->pid);

    for (int i = 0; i < list_size(p->tabla_1er_nivel); i++) {
        EntradaNivel* nivel1 = list_get(p->tabla_1er_nivel, i);
        if (!nivel1) continue;

        for (int j = 0; j < list_size(nivel1->siguiente_nivel); j++) {
            EntradaNivel* nivel2 = list_get(nivel1->siguiente_nivel, j);
            if (!nivel2) continue;

            for (int k = 0; k < list_size(nivel2->siguiente_nivel); k++) {
                EntradaFinal* final = list_get(nivel2->siguiente_nivel, k);
                if (final && final->presente) {
                    //log_info(loggerMemoria, "Página Virtual → Frame %d", final->nro_frame);
                }
            }
        }
    }
}

void* crear_tabla_nivel(int nivel_actual, int niveles_totales, int* paginas_restantes) {
    t_list* tabla = list_create();

    for (int i = 0; i < ENTRADAS_POR_TABLA; i++) {
        if (nivel_actual == niveles_totales) {
            // Nivel hoja: EntradaFinal
            if (*paginas_restantes <= 0) {
                EntradaFinal* final = malloc(sizeof(EntradaFinal));
                final->numero_entrada = i;
                final->nro_frame = -1;
                final->presente = false;
                list_add(tabla, final);
                continue;
            }

            EntradaFinal* final = malloc(sizeof(EntradaFinal));
            final->numero_entrada = i;
            final->nro_frame = -1;

            for (int j = 0; j < cant_paginas; j++) {
                if (!paginas_ocupadas[j]) {
                    paginas_ocupadas[j] = true;
                    final->nro_frame = j;
                    //log_info(loggerMemoria, "Asignado frame %d a página %d", j, *paginas_restantes);
                    break;
                }
            }

            if (final->nro_frame == -1) {
                //log_error(loggerMemoria, "No hay marcos disponibles");
                free(final);
                list_add(tabla, NULL);
                continue;
            }

            final->presente = true;
            memset(memoria + final->nro_frame * tam_pagina, 0, tam_pagina);
            //log_info(loggerMemoria, "Nivel %d - Entrada %d - Presente: %d - Frame: %d", nivel_actual, i, final->presente, final->nro_frame);
            list_add(tabla, final);
            (*paginas_restantes)--;

        } else {
            // Nivel intermedio: EntradaNivel
            EntradaNivel* entrada = malloc(sizeof(EntradaNivel));
            entrada->numero_entrada = i;
            entrada->siguiente_nivel = crear_tabla_nivel(nivel_actual + 1, niveles_totales, paginas_restantes);
            list_add(tabla, entrada);
        }
    }

    return tabla;
}

void destruir_procesoEnMemoria(ProcesoEnMemoria* proceso) {
    Metricas* m = proceso->metricas;
    log_info(loggerMemoria,
        "## PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: %d; Inst.Sol.: %d; SWAP: %d; Mem.Prin.: %d; Lec.Mem.: %d; Esc.Mem.: %d",
        proceso->pid,
        m->accesos_tabla_paginas,
        m->instrucciones_solicitadas,
        m->bajadas_a_swap,
        m->subidas_a_memoria,
        m->lecturas_memoria,
        m->escrituras_memoria
    );

    destruir_nivel(proceso->tabla_1er_nivel, 0, cantidad_niveles);  // <-- este valor lo tenés en config

    free(proceso->path);
    free(proceso->metricas);
    free(proceso);
}

void destruir_nivel(t_list* nivel, int nivel_actual, int niveles_totales) {
    for (int i = 0; i < list_size(nivel); i++) {
        void* entrada = list_get(nivel, i);

        if (nivel_actual == niveles_totales - 1) {
            EntradaFinal* entradaFinal = (EntradaFinal*) entrada;
            if(entradaFinal->presente){
                paginas_ocupadas[entradaFinal->nro_frame] = false;
            }
            free(entradaFinal);
        } else {
            EntradaNivel* entradaIntermedia = (EntradaNivel*) entrada;
            destruir_nivel(entradaIntermedia->siguiente_nivel, nivel_actual + 1, niveles_totales);
            
            free(entradaIntermedia);
        }
    }

    list_destroy(nivel);  // destruye la lista actual
}

int buscar_frame_en_tablas(int pid, int pagina) {
    char* clave = string_itoa(pid);
    ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
    free(clave);

    if (!proceso) {
        //log_error(loggerMemoria, "PID %d no encontrado", pid);
        return -1;
    }
    int contador_entradas = 0;
    int entradas_por_tabla = ENTRADAS_POR_TABLA;  // cantidad de entradas por tabla   
    int nro_pagina = pagina;

    t_list* nivel_actual = proceso->tabla_1er_nivel;

    for (int nivel = 0; nivel < cantidad_niveles; nivel++) {
        // Contabilizar acceso a tabla de páginas
        proceso->metricas->accesos_tabla_paginas++;
        contador_entradas++;
        //printf("sume %d entradas \n", contador_entradas);
        int exp = cantidad_niveles - nivel - 1;
        int divisor = 1;
        for (int i = 0; i < exp; i++)
            divisor *= entradas_por_tabla;

        int indice = (nro_pagina / divisor) % entradas_por_tabla;

        void* entrada = list_get(nivel_actual, indice);
        if (!entrada) {
            //log_error(loggerMemoria, "No se encontró entrada en nivel %d, índice %d", nivel, indice);
            return -1;
        }

        if (nivel == cantidad_niveles - 1) {
            // Último nivel: EntradaFinal
            //proceso->metricas->accesos_tabla_paginas++;
            EntradaFinal* entradaFinal = (EntradaFinal*) entrada;
            if (!entradaFinal->presente) {
                //log_info(loggerMemoria, "PAGE FAULT - Página %d del PID %d no está presente", pagina, pid);
                return -1;  // Se debe manejar como Page Fault afuera
            }
            
            return entradaFinal->nro_frame;
        } else {
            // Nivel intermedio: EntradaNivel
            EntradaNivel* entradaIntermedia = (EntradaNivel*) entrada;
            nivel_actual = entradaIntermedia->siguiente_nivel;
        }
    }

    // Nunca debería llegar acá
    //log_error(loggerMemoria, "Error inesperado buscando frame de página %d", pagina);
    return -1;
}

void* serializar_para_swap(ProcesoEnMemoria* aSerializar, size_t* tamanioBuffer) {
    uint32_t cantPaginas = contar_paginas_presentes(aSerializar);

    // Calculamos tamaño: uint32_t por la cantidad de páginas + (para cada página: nro_pagina + contenido)
    *tamanioBuffer = sizeof(uint32_t) + cantPaginas * (sizeof(uint32_t) + tam_pagina);

    void* buffer = malloc(*tamanioBuffer);
    size_t offset = 0;

    // Escribimos la cantidad de páginas
    memcpy(buffer + offset, &cantPaginas, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    for (int i = 0; i < list_size(aSerializar->tabla_1er_nivel); i++) {
        EntradaNivel* entradaNivel1 = (EntradaNivel*) list_get(aSerializar->tabla_1er_nivel, i);

        for (int j = 0; j < list_size(entradaNivel1->siguiente_nivel); j++) {
            EntradaFinal* entradaFinal = (EntradaFinal*) list_get(entradaNivel1->siguiente_nivel, j);

            if (entradaFinal->presente) {
                uint32_t numeroDePagina = calcular_numero_pagina(i, j); // asumido que lo tenés implementado

                // Guardamos número de páginas
                memcpy(buffer + offset, &numeroDePagina, sizeof(uint32_t));
                offset += sizeof(uint32_t);

                // Guardamos contenido de página
                void* valor = valor_en_frame(entradaFinal->nro_frame); // valor_en_frame devuelve un puntero a void
                memcpy(buffer + offset, valor, tam_pagina);
                offset += tam_pagina;

                // Marcamos como no presente
                entradaFinal->presente = false;
            }
        }
    }

    return buffer;
}
void* valor_en_frame(int frame) {

    paginas_ocupadas[frame] = false;  // Marcar el frame como libre
    return memoria + (frame * tam_pagina);  // Devuelvo puntero al contenido
}

uint32_t calcular_numero_pagina(int entrada_1er_nivel, int entrada_2do_nivel) {
    return (uint32_t)(entrada_1er_nivel * ENTRADAS_POR_TABLA + entrada_2do_nivel);
}
uint32_t contar_paginas_presentes(ProcesoEnMemoria* proceso) {
    return cantidad_de_paginas_presentes(proceso->tabla_1er_nivel, 0, cantidad_niveles);
}

uint32_t cantidad_de_paginas_presentes(t_list* nivel_actual, int nivel, int niveles_totales) {
    uint32_t cantidad = 0;

    for (int i = 0; i < list_size(nivel_actual); i++) {
        void* entrada = list_get(nivel_actual, i);

        if (nivel == niveles_totales - 1) {
            // Último nivel: EntradaFinal
            EntradaFinal* entradaFinal = (EntradaFinal*) entrada;
            if (entradaFinal->presente)
                cantidad++;
        } else {
            // Nivel intermedio: EntradaNivel
            EntradaNivel* entradaIntermedia = (EntradaNivel*) entrada;
            cantidad += cantidad_de_paginas_presentes(entradaIntermedia->siguiente_nivel, nivel + 1, niveles_totales);
        }
    }

    return cantidad;
}

void suspension_de_proceso(ProcesoEnMemoria* proceso) { 
    FILE* archivoSwap = fopen("swapfile.bin", "rb+");
    if (!archivoSwap) return;
    fseek(archivoSwap, 0, SEEK_END);
    long offset = ftell(archivoSwap);
    long* offset_ptr = malloc(sizeof(long));
    *offset_ptr = offset;
    dictionary_put(offsetSwap, string_itoa(proceso->pid), offset_ptr);
    //printf("offset: %ld",offset );
    int placeholder = 0;
    long pos_cant = ftell(archivoSwap);
    fwrite(&placeholder, sizeof(int), 1, archivoSwap);

    int paginas_guardadas = 0;
    suspender_paginas(proceso->tabla_1er_nivel, 0, 0, archivoSwap, &paginas_guardadas);
    proceso->metricas->bajadas_a_swap++;

    // Volvemos y escribimos cantidad real
    fseek(archivoSwap, pos_cant, SEEK_SET);
    //printf("las paginas a guardar son en el fwrite: %d", paginas_guardadas);
    fwrite(&paginas_guardadas, sizeof(int), 1, archivoSwap);
    //fputc('\n', archivoSwap);
    fclose(archivoSwap);
}


void suspender_paginas(t_list* nivel, int nivel_actual, int pagina_base, FILE* archivoSwap, int* paginas_guardadas) {
    for (int i = 0; i < list_size(nivel); i++) {
        void* entrada = list_get(nivel, i);
        if (!entrada) continue;

        if (nivel_actual == cantidad_niveles - 1) {
            EntradaFinal* final = (EntradaFinal*) entrada;

            if (!final->presente) continue;

            int pagina_logica = pagina_base + i;

            fwrite(&pagina_logica, sizeof(int), 1, archivoSwap);
            fwrite(memoria + final->nro_frame * tam_pagina, tam_pagina, 1, archivoSwap);

            paginas_ocupadas[final->nro_frame] = false;
            final->presente = false;

            (*paginas_guardadas)++;
        } else {
            EntradaNivel* intermedio = (EntradaNivel*) entrada;
            int nueva_base = pagina_base + i * (int)pow(ENTRADAS_POR_TABLA, cantidad_niveles - nivel_actual - 1);
            suspender_paginas(intermedio->siguiente_nivel, nivel_actual + 1, nueva_base, archivoSwap, paginas_guardadas);
        }
    }
}
void des_suspension_de_proceso(ProcesoEnMemoria* proceso) {
    char* key = string_itoa(proceso->pid);
    long* offset_ptr = dictionary_get(offsetSwap, key);
    free(key);

    proceso->metricas->subidas_a_memoria++;
    if (!offset_ptr) return;

    FILE* archivoSwap = fopen("swapfile.bin", "rb");
    if (!archivoSwap) return;

    fseek(archivoSwap, *offset_ptr, SEEK_SET);
    int cantidad_paginas;
    fread(&cantidad_paginas, sizeof(int), 1, archivoSwap);
    //printf("la cantidad de paginas es:%d \n", cantidad_paginas);
    desuspender_paginas(proceso, archivoSwap, cantidad_paginas);
    liberar_espacio_swap(archivoSwap,proceso->pid);

    fclose(archivoSwap);
}

void desuspender_paginas(ProcesoEnMemoria* proceso, FILE* archivoSwap, int paginas_a_recuperar) {
    for (int p = 0; p < paginas_a_recuperar; p++) {
        int pagina_logica;
        fread(&pagina_logica, sizeof(int), 1, archivoSwap);

        void* contenido = malloc(tam_pagina);
        fread(contenido, tam_pagina, 1, archivoSwap);

        // Buscar marco libre
        int frame = -1;
        for (int i = 0; i < cant_paginas; i++) {
            if (!paginas_ocupadas[i]) {
                frame = i;
                paginas_ocupadas[i] = true;
                break;
            }
        }

        if (frame == -1) {
            //log_error(loggerMemoria, "❌ No hay marcos libres para página %d", pagina_logica);
            free(contenido);
            continue;
        }

        // Ir al nivel correcto
        t_list* nivel = proceso->tabla_1er_nivel;
        for (int nivel_actual = 0; nivel_actual < cantidad_niveles - 1; nivel_actual++) {
            int indice = (pagina_logica / (int)pow(ENTRADAS_POR_TABLA, cantidad_niveles - nivel_actual - 1)) % ENTRADAS_POR_TABLA;

            if (indice >= list_size(nivel)) {
                //log_error(loggerMemoria, "❌ Índice fuera de rango (nivel intermedio) al recuperar página %d", pagina_logica);
                free(contenido);
                continue;
            }

            EntradaNivel* entrada = list_get(nivel, indice);
            if (!entrada) {
                //log_error(loggerMemoria, "❌ Entrada NULL en nivel intermedio al recuperar página %d", pagina_logica);
                free(contenido);
                continue;
            }

            nivel = entrada->siguiente_nivel;
        }

        int final_idx = pagina_logica % ENTRADAS_POR_TABLA;

        if (final_idx >= list_size(nivel)) {
            //log_error(loggerMemoria, "❌ Índice fuera de rango en nivel final para página %d", pagina_logica);
            free(contenido);
            continue;
        }

        EntradaFinal* final = list_get(nivel, final_idx);

        if (!final) {
            //log_error(loggerMemoria, "❌ EntradaFinal NULL para página %d", pagina_logica);
            free(contenido);
            continue;
        }

        // Cargar contenido
        final->presente = true;
        final->nro_frame = frame;
        memcpy(memoria + frame * tam_pagina, contenido, tam_pagina);

        //printf("✅ Página %d restaurada en Frame %d | EntradaFinal en %p\n", pagina_logica, frame, (void*)final);
        free(contenido);
    }
}

void asignar_valor_en_frame(int frame, void* valor) {
    void* destino = memoria + (frame * tam_pagina);
    memcpy(destino, valor, tam_pagina);
    paginas_ocupadas[frame] = true;
}

void liberar_espacio_swap(FILE* archivoSwap, int pid){
    char* key = string_itoa(pid);
    dictionary_remove(offsetSwap,key);
    free(key);
}



void realizar_dump_memory(int pid) {
    char* clave = string_itoa(pid);
    ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
    free(clave);

    if (!proceso) {
        //log_warning(loggerMemoria, "DUMP - Proceso %d no encontrado", pid);
        return;
    }

    time_t timestamp = time(NULL);
    char nombre_archivo[256];
    snprintf(nombre_archivo, sizeof(nombre_archivo), "%s/%d-%ld.dmp", path_base, pid, timestamp);

    FILE* archivo = fopen(nombre_archivo, "wb");
    if (!archivo) {
        //log_error(loggerMemoria, "No se pudo crear archivo de dump: %s", nombre_archivo);
        return;
    }

    int paginas_total = (proceso->tamanio + tam_pagina - 1) / tam_pagina;
    int paginas_escritas = 0;

    recorrer_niveles_para_dump(proceso->tabla_1er_nivel, 1, archivo, &paginas_escritas, paginas_total);

    fclose(archivo);
    //log_info(loggerMemoria, "Dump de memoria escrito: %s", nombre_archivo);
    log_info(loggerMemoria, "## PID: %d - Memory Dump solicitado", pid);
}

void recorrer_niveles_para_dump(t_list* nivel_actual, int nivel, FILE* archivo, int* paginas_escritas, int paginas_total) {
    if (!nivel_actual || *paginas_escritas >= paginas_total) return;

    for (int i = 0; i < list_size(nivel_actual); i++) {
        if (*paginas_escritas >= paginas_total) break;

        if (nivel == cantidad_niveles) {
            // Último nivel: EntradaFinal
            EntradaFinal* entrada = list_get(nivel_actual, i);

            if (entrada->presente) {
                void* datos = memoria + (entrada->nro_frame * tam_pagina);
                fwrite(datos, 1, tam_pagina, archivo);
            } else {
                char* ceros = calloc(1, tam_pagina);
                fwrite(ceros, 1, tam_pagina, archivo);
                free(ceros);
            }

            (*paginas_escritas)++;
        } else {
            // Nivel intermedio: EntradaNivel
            EntradaNivel* entrada = list_get(nivel_actual, i);
            recorrer_niveles_para_dump(entrada->siguiente_nivel, nivel + 1, archivo, paginas_escritas, paginas_total);
        }
    }
}