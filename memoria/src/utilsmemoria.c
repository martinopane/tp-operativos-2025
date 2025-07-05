#include "main.h"



void* atender_cpu(void* args) {

    datos_atender_cliente* cliente = (datos_atender_cliente*) args;
    int cliente_fd = cliente->cliente_fd;
    //char* version = cliente->version;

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

                char* clave = string_itoa(pedido.pid);
                ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
                free(clave);

                if (!proceso) {
                    log_error(loggerMemoria, "PID %d no encontrado", pedido.pid);
                    break;
                }

                proceso->metricas->lecturas_memoria++;

                log_info(loggerMemoria, "READ recibido - PID: %d, Dirección física: %d, Cantidad: %d",
                        pedido.pid, pedido.direccion_fisica, pedido.cantidad);

                char* datos = malloc(pedido.cantidad);
                memcpy(datos, memoria + pedido.direccion_fisica, pedido.cantidad);

                send(cliente_fd, &pedido.cantidad, sizeof(uint32_t), 0);
                send(cliente_fd, datos, pedido.cantidad, 0);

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
                    log_error(loggerMemoria, "PID %d no encontrado", pid);
                    free(valor);
                    break;
                }

                proceso->metricas->escrituras_memoria++;

                memcpy(memoria + direccion_fisica, valor, longitud);

                log_info(loggerMemoria, "WRITE exitoso - PID %d - Dirección física: %d - Valor: %s",
                        pid, direccion_fisica, valor);

                free(valor);
                break;
            }
            case TRADUCIR_PAGINA: {
                int pid, pagina;

                // Recibir PID
                if (recv(cliente_fd, &pid, sizeof(int), 0) <= 0) break;

                // Recibir número de página
                if (recv(cliente_fd, &pagina, sizeof(int), 0) <= 0) break;

                log_info(loggerMemoria, "CPU pidió traducción: PID %d - Página %d", pid, pagina);

                // Buscar el marco
                int marco = buscar_frame_en_tablas(pid, pagina);  // 🔽 Implementamos ahora

                send(cliente_fd, &marco, sizeof(int), 0);

                break;
            }

            default:
                log_warning(loggerMemoria, "Código desconocido: %d", cod_op);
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
        t_config* configMemoria = iniciar_config("memoria.config");
        tam_memoria = config_get_int_value(configMemoria, "TAM_MEMORIA");
        tam_pagina = config_get_int_value(configMemoria, "TAM_PAGINA");   
        cant_paginas = tam_memoria / tam_pagina;
        int paginas_necesarias = (proceso->tamanio + tam_pagina - 1) / tam_pagina;
        log_info(loggerMemoria, "Se requieren %d páginas para el proceso", paginas_necesarias);

       

        if (hay_espacio_para(paginas_necesarias,cant_paginas)) {
            
            
            guardar_proceso(proceso->PID, proceso->path, proceso->tamanio, paginas_necesarias);
            char* mensaje_ok = "OK";
            uint32_t len = strlen(mensaje_ok) + 1;

            send(cliente_fd, &len, sizeof(uint32_t), 0);  // Primero el tamaño del mensaje
            send(cliente_fd, mensaje_ok, len, 0);
                    
        } else {
            log_warning(loggerMemoria, "No hay espacio para el proceso.");
            char* mensaje_error = "ERROR";
            uint32_t len = strlen(mensaje_error) + 1;

            send(cliente_fd, &len, sizeof(uint32_t), 0);
            send(cliente_fd, mensaje_error, len, 0);
        }

        
        destruir_proceso(proceso);
        config_destroy(configMemoria);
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
    ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, pid_key);
    proceso->metricas->instrucciones_solicitadas++;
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
             fclose(archivo);

            // TRIM correcto usando commons
            string_trim_right(&linea);

            return linea; // ¡La retorna y el caller debe hacer free()!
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
    ProcesoEnMemoria* proceso = dictionary_remove(tablaProcesos, pid_key);

    if (proceso != NULL) {
        destruir_procesoEnMemoria(proceso);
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

    t_config* configMemoria = iniciar_config("/home/utnso/tp-2025-1c-Mac-nnifico/memoria/memoria.config");
    int entradas_por_tabla = config_get_int_value(configMemoria, "ENTRADAS_POR_TABLA");
    config_destroy(configMemoria);
    // Creamos el proceso
    ProcesoEnMemoria* proceso = malloc(sizeof(ProcesoEnMemoria));
    proceso->pid = pid;
    proceso->path = strdup(path_archivo);
    proceso->tamanio = tamanio;
    proceso->tabla_1er_nivel = list_create();

    proceso->metricas = malloc(sizeof(Metricas));
    proceso->metricas->accesos_tabla_paginas = 0;
    proceso->metricas->instrucciones_solicitadas = 0;
    proceso->metricas->bajadas_a_swap = 0;
    proceso->metricas->subidas_a_memoria = 1;
    proceso->metricas->lecturas_memoria = 0;
    proceso->metricas->escrituras_memoria = 0;

    int paginas_restantes = paginas_necesarias;
    int entrada_1er = 0;

    while (paginas_restantes > 0) {
        EntradaPrimerNivel* entrada1 = malloc(sizeof(EntradaPrimerNivel));
        entrada1->entrada_1er_nivel = entrada_1er++;
        entrada1->tabla_2do_nivel = list_create();

        for (int e2 = 0; e2 < entradas_por_tabla && paginas_restantes > 0; e2++) {
            int frame = -1;

            for (int i = 0; i < cant_paginas; i++) {
                if (!paginas_ocupadas[i]) {
                    paginas_ocupadas[i] = true;
                    frame = i;
                    break;
                }
            }

            if (frame == -1) {
                log_error(loggerMemoria, "Sin marcos disponibles para PID %d", pid);
                // Libera todo lo reservado hasta ahora
                destruir_procesoEnMemoria(proceso); // función que libera recursivamente
                return;
            }

            EntradaSegundoNivel* entrada2 = malloc(sizeof(EntradaSegundoNivel));
            entrada2->entrada_2do_nivel = e2;
            entrada2->nro_frame = frame;
            entrada2->presente = true;

            list_add(entrada1->tabla_2do_nivel, entrada2);
            paginas_restantes--;
        }

        list_add(proceso->tabla_1er_nivel, entrada1);
    }

    // Guardar en la tabla de procesos
    char* clave = string_itoa(pid);
    dictionary_put(tablaProcesos, clave, proceso);
    free(clave);

    log_info(loggerMemoria, "Proceso %d guardado con paginación multinivel", pid);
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

    for (t_link_element* e1 = proceso->tabla_1er_nivel->head; e1 != NULL; e1 = e1->next) {
        EntradaPrimerNivel* tabla1 = e1->data;
        list_destroy_and_destroy_elements(tabla1->tabla_2do_nivel, free);
        free(tabla1);
    }
    list_destroy(proceso->tabla_1er_nivel);
    free(proceso->path);
    free(proceso->metricas);
    free(proceso);

}

int traducir_direccion_logica(int pid, int direccion_logica) {
    // Obtener info de configuración
    t_config* configMemoria = iniciar_config("memoria.config");
    int entradas_por_tabla = config_get_int_value(configMemoria, "ENTRADAS_POR_TABLA");
    int tam_pagina = config_get_int_value(configMemoria, "TAM_PAGINA");
    config_destroy(configMemoria);

    // Cálculo de índices
    int entradas_bits = (int) log2(entradas_por_tabla);
    int offset_bits = (int) log2(tam_pagina);

    int desplazamiento = direccion_logica & ((1 << offset_bits) - 1); // offset
    int entrada_2do = (direccion_logica >> offset_bits) & ((1 << entradas_bits) - 1);
    int entrada_1er = direccion_logica >> (offset_bits + entradas_bits);

    log_info(loggerMemoria, "PID %d - Dirección lógica: %d → E1: %d, E2: %d, offset: %d",
             pid, direccion_logica, entrada_1er, entrada_2do, desplazamiento);

    // Buscar el proceso
    char* clave = string_itoa(pid);
    ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
    free(clave);

    if (!proceso) {
        log_error(loggerMemoria, "PID %d no encontrado en tabla de procesos", pid);
        return -1;
    }

    // Obtener entrada de primer nivel
    EntradaPrimerNivel* tabla1 = list_get(proceso->tabla_1er_nivel, entrada_1er);
    proceso->metricas->accesos_tabla_paginas++;
    if (!tabla1) {
        log_error(loggerMemoria, "Entrada de 1er nivel %d no válida", entrada_1er);
        return -1;
    }

    // Obtener entrada de segundo nivel
    EntradaSegundoNivel* entrada = list_get(tabla1->tabla_2do_nivel, entrada_2do);
     proceso->metricas->accesos_tabla_paginas++;
    if (!entrada || !entrada->presente) {
        log_error(loggerMemoria, "Entrada de 2do nivel %d no válida o no presente", entrada_2do);
        return -1;
    }

    int frame = entrada->nro_frame;
    int direccion_fisica = frame * tam_pagina + desplazamiento;

    log_info(loggerMemoria, "PID %d - Dirección física traducida: %d", pid, direccion_fisica);

    return direccion_fisica;
}


int buscar_frame_en_tablas(int pid, int pagina) {
    char* clave = string_itoa(pid);
    ProcesoEnMemoria* proceso = dictionary_get(tablaProcesos, clave);
    free(clave);

    if (!proceso) {
        log_error(loggerMemoria, "PID %d no encontrado para traducción", pid);
        return -1;
    }

    t_config* config = iniciar_config("memoria.config");
    int entradas_por_tabla = config_get_int_value(config, "ENTRADAS_POR_TABLA");
    config_destroy(config);

    int entrada_1er = pagina / entradas_por_tabla;
    int entrada_2do = pagina % entradas_por_tabla;

    proceso->metricas->accesos_tabla_paginas++;  // Acceso 1er nivel
    EntradaPrimerNivel* nivel1 = list_get(proceso->tabla_1er_nivel, entrada_1er);
    if (!nivel1) {
        log_error(loggerMemoria, "Entrada 1er nivel inválida (%d)", entrada_1er);
        return -1;
    }

    proceso->metricas->accesos_tabla_paginas++;  // Acceso 2do nivel
    EntradaSegundoNivel* nivel2 = list_get(nivel1->tabla_2do_nivel, entrada_2do);
    if (!nivel2 || !nivel2->presente) {
        log_error(loggerMemoria, "Entrada 2do nivel inválida o no presente (%d)", entrada_2do);
        return -1;
    }

    return nivel2->nro_frame;
}

void* serializar_para_swap(ProcesoEnMemoria* aSerializar, size_t* tamanioBuffer){

    uint32_t cantPaginas = contar_paginas_presentes(aSerializar);

    *tamanioBuffer += sizeof(uint32_t); // para cantPaginas
    *tamanioBuffer += cantPaginas * (sizeof(uint32_t) + tam_pagina); // por página: nro_pagina + contenido

    void* buffer = malloc(*tamanioBuffer);
    size_t offset = 0;

    //Agrego la cantidad de paginas presentes
        memcpy(buffer + offset, &cantPaginas, sizeof(uint32_t));
        offset += sizeof(uint32_t);

    for(int i = 0; i < ENTRADAS_POR_TABLA; i++){

        EntradaPrimerNivel* entradaPrimerNivelActual = list_get (aSerializar->tabla_1er_nivel, i);

        for(int j = 0; j < ENTRADAS_POR_TABLA; j++){

            EntradaSegundoNivel* entradaSegundoNivelActual = list_get (entradaPrimerNivelActual->tabla_2do_nivel, j);

            if(entradaSegundoNivelActual->presente){

                uint32_t numeroDePagina = calcular_numero_pagina(entradaPrimerNivelActual->entrada_1er_nivel, entradaSegundoNivelActual->entrada_2do_nivel);

                //Agrego los datos de la pagina
                    memcpy(buffer + offset, &numeroDePagina, sizeof(uint32_t));
                    offset += sizeof(uint32_t);

                    void* valor = valor_en_frame(entradaSegundoNivelActual->nro_frame);
                    memcpy(buffer + offset, valor, tam_pagina);
                    offset += tam_pagina;

                //Ya no estarian presentes
                    entradaSegundoNivelActual->presente = false;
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

uint32_t cantidad_de_paginas_presentes(ProcesoEnMemoria* proceso){

    uint32_t cantDePaginas = 0;
        
    for(int i = 0; i < ENTRADAS_POR_TABLA; i++){

        EntradaPrimerNivel* entradaPrimerNivelActual = list_get (proceso->tabla_1er_nivel, i);

        for(int j = 0; j < ENTRADAS_POR_TABLA; j++){

            EntradaSegundoNivel* entradaSegundoNivelActual = list_get (entradaPrimerNivelActual->tabla_2do_nivel, j);

            if(entradaSegundoNivelActual->presente){
                cantDePaginas++;
            }

        }

    }
    return cantDePaginas;
}

void suspension_de_proceso(ProcesoEnMemoria* proceso){

    size_t tamanioBuffer = 0;
    void* buffer = serializar_para_swap(proceso, &tamanioBuffer);

    FILE* archivoSwap = fopen("swapfile.bin", "rb+");

    fseek(archivoSwap, 0, SEEK_END); //Voy al final
    long posicion_inicio = ftell(archivoSwap); //Veo el offset
    fwrite(buffer, 1, tamanioBuffer, archivoSwap);

    long* pos_ptr = malloc(sizeof(long));
    *pos_ptr = posicion_inicio;
    dictionary_put(offsetSwap, string_itoa(proceso->pid), pos_ptr); //Digo en que parte del swap estan los datos del pid

    free(buffer);
    fclose(archivoSwap);
}

void des_suspension_de_proceso(ProcesoEnMemoria* proceso){

    int frame = 0;
    FILE* archivoSwap = fopen("swapfile.bin", "rb+");

    char* key = string_itoa(proceso->pid);
    long* posicionSwap = dictionary_get(offsetSwap, key);
    free(key);
    size_t cantPaginas = 0;

    fseek(archivoSwap, *posicionSwap, SEEK_SET); //Voy a donde escribi las cosas
    fread(&cantPaginas, sizeof(uint32_t), 1, archivoSwap);

    for(int i = 0; i < cantPaginas; i++){

        uint32_t numeroDePagina = 0;
        fread(&numeroDePagina, sizeof(uint32_t), 1, archivoSwap);

        void* valor = malloc(tam_pagina);
        fread(valor, tam_pagina, 1, archivoSwap);

        uint32_t entrada_1er_nivel = numeroDePagina / ENTRADAS_POR_TABLA;
        uint32_t entrada_2do_nivel = numeroDePagina % ENTRADAS_POR_TABLA;

        EntradaPrimerNivel* entradaPrimerNivelActual = list_get(proceso->tabla_1er_nivel, entrada_1er_nivel);
        EntradaSegundoNivel* entradaSegundoNivelActual = list_get (entradaPrimerNivelActual->tabla_2do_nivel, entrada_2do_nivel);

        entradaSegundoNivelActual->presente = true;
        while(paginas_ocupadas[frame]){
            frame++;
        }

        entradaSegundoNivelActual->nro_frame = frame;
        asignar_valor_en_frame(entradaSegundoNivelActual->nro_frame, valor);
        free(valor);
    }

    liberar_espacio_swap(archivoSwap, proceso->pid);
    fclose(archivoSwap);
}

void asignar_valor_en_frame(int frame, void* valor) {
    void* destino = memoria + (frame * tam_pagina);
    memcpy(destino, valor, tam_pagina);
    paginas_ocupadas[frame] = true;
}

void liberar_espacio_swap(FILE* archivoSwap, int pid){

}