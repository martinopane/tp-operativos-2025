#include "utilsCache.h"
#include "../main.h"

void inicializar_cache(t_config* config) {
    entradas_cache = config_get_int_value(config, "ENTRADAS_CACHE");
    algoritmo_cache = strdup(config_get_string_value(config, "REEMPLAZO_CACHE")); // FIFO o LRU
    retardo_cache = config_get_int_value(config, "RETARDO_CACHE");
    tam_pagina = 4096;  // O cargarlo desde config si lo tenés ahí

    if (entradas_cache > 0) {
        cache = list_create();
        puntero_cache = 0;
        //log_info(   loggerCpu, "Caché habilitada - Entradas: %d - Algoritmo: %s", entradas_cache, algoritmo_cache);
    } else {
        cache = NULL;
        //log_info(loggerCpu, "Caché deshabilitada.");
    }
}


void reemplazar_entrada_cache(entrada_cache* nueva) {
    int reemplazo_realizado = 0;

    if (strcmp(algoritmo_cache, "CLOCK") == 0) {
        int entradas = entradas_cache;
        int contador = 0;

        while (contador < entradas * 2) {  // hasta 2 vueltas
            entrada_cache* entrada = list_get(cache, puntero_cache);

            if (!entrada->bit_uso) {
                liberar_entrada_cache(entrada);
                list_replace(cache, puntero_cache, nueva);
                reemplazo_realizado = 1;
                puntero_cache = (puntero_cache + 1) % entradas_cache;
                break;
            } else {
                entrada->bit_uso = false;
            }

            puntero_cache = (puntero_cache + 1) % entradas_cache;
            contador++;
        }

    } else if (strcmp(algoritmo_cache, "CLOCK-M") == 0) {
        int total = entradas_cache;

        while (!reemplazo_realizado) {

            // FASE 1
            //printf("\n[FASE 1: uso = 0, modificado = 0]\n");
            for (int i = 0; i < total; i++) {
                entrada_cache* e = list_get(cache, puntero_cache);

                if (!e->bit_uso && !e->bit_modificado) {
                    //printf("→ Reemplazo en entrada %d (PID=%d, Página=%d) [FASE 1]\n",
                        //puntero_cache, e->pid, e->pagina);
                    liberar_entrada_cache(e);
                    list_replace(cache, puntero_cache, nueva);
                    puntero_cache = (puntero_cache + 1) % total;
                    reemplazo_realizado = 1;
                    return;
                }

                puntero_cache = (puntero_cache + 1) % total;
            }

            // FASE 2
            //printf("\n[FASE 2: uso = 0, modificado = 1]\n");
            for (int i = 0; i < total; i++) {
                entrada_cache* e = list_get(cache, puntero_cache);

                if (!e->bit_uso && e->bit_modificado) {
                    //printf("→ Reemplazo en entrada %d (PID=%d, Página=%d) [FASE 2]\n",
                        //puntero_cache, e->pid, e->pagina);
                    liberar_entrada_cache(e);
                    list_replace(cache, puntero_cache, nueva);
                    puntero_cache = (puntero_cache + 1) % total;
                    reemplazo_realizado = 1;
                    return;
                }

                // Reinicio uso
                e->bit_uso = false;
                puntero_cache = (puntero_cache + 1) % total;
            }

            //printf("→ Ninguna entrada reemplazada, reiniciando ciclo...\n");
        }
    }

    if (!reemplazo_realizado) {
        //log_error(loggerCpu, "No se pudo realizar reemplazo en caché");
    }
}

void liberar_entrada_cache(entrada_cache* e) {
    if (e->bit_modificado) {
    //log_info(loggerCpu, "CACHE EVICT - Página modificada. Enviando a Memoria: PID %d - Página %d", e->pid, e->pagina);
    enviar_pagina_a_memoria(e->pid, e->pagina, e->contenido); // ✴️ tenés que implementar esta función
    }
    else{
        //printf("Pagina eliminada de cache: PID %d - Página %d", e->pid, e->pagina);
    }
    free(e->contenido);
    free(e);
}

void liberar_cache() {
    if (!cache){
     return;  // Si la cache no está inicializada, salgo.
    }
    int cantidad = list_size(cache);

    for (int i = 0; i < cantidad; i++) {
        entrada_cache* e = list_get(cache, i);
        liberar_entrada_cache(e); 
    }

    list_clean(cache);

    //list_destroy(cache);
    //cache = NULL;
}

void agregar_a_cache(int pid, int pagina, int direccion_fisica_base, bool modificado) {
    if (cache == NULL) return;

    entrada_cache* nueva = malloc(sizeof(entrada_cache));
    nueva->pid = pid;
    nueva->pagina = pagina;
    nueva->direccion_fisica = direccion_fisica_base;  // ✅ Guardamos la dirección física base
    nueva->contenido = calloc(1, tam_pagina);  // Se inicializa vacía (clave)
    nueva->bit_uso = true;
    nueva->bit_modificado = modificado;

    if (list_size(cache) < entradas_cache) {
        list_add(cache, nueva);
    } else {
        reemplazar_entrada_cache(nueva);  
    }

    log_info(loggerCpu, "PID: %d - CACHE ADD - Página: %d", pid, pagina);
}

entrada_cache* consultar_cache(int pid, int pagina) {
    if (cache == NULL) return NULL;

    for (int i = 0; i < list_size(cache); i++) {
        entrada_cache* entrada = list_get(cache, i);
        if (entrada->pid == pid && entrada->pagina == pagina) {
            entrada->bit_uso = true;
            log_info(loggerCpu, "PID: %d - CACHE HIT - Página: %d", pid, pagina);
            return entrada;
        }
    }

    log_info(loggerCpu, "PID: %d - CACHE MISS - Página: %d", pid, pagina);
    return NULL;
}


void escribir_en_cache(int pid, int direccion_logica, const char* valor) {
    int pagina = direccion_logica / tam_pagina;
    int offset = direccion_logica % tam_pagina;
    //int direccion_fisica = traducir_direccion_logica_cpu(pid, direccion_logica);  
    int longitud = strlen(valor); // ✅ Sin +1 para no incluir el '\0'

    if (offset + longitud > tam_pagina) {
        //log_error(loggerCpu, "WRITE inválido: el valor excede los límites de la página");
        return;
    }

    entrada_cache* entrada = consultar_cache(pid, pagina);

    if (!entrada) {
        // MISS: hay que pedir la página
        int direccion_fisica = traducir_direccion_logica_cpu(pid, direccion_logica);  
        int direccion_fisica_base = direccion_fisica - (direccion_fisica % tam_pagina);
        char* contenido = pedir_pagina_completa_a_memoria(direccion_fisica_base, pid);
        if (!contenido) {
            //log_error(loggerCpu, "No se pudo obtener la página de Memoria");
            return;
        }

        agregar_a_cache(pid, pagina, direccion_fisica_base, false);  // ✅ Guardo la dirección física base (frame)
        entrada = consultar_cache(pid, pagina);
        memcpy(entrada->contenido, contenido, tam_pagina);
        free(contenido);
    }

    memcpy(entrada->contenido + offset, valor, longitud);  // ✅ Escribo en caché
    entrada->bit_modificado = true;
    entrada->bit_uso = true;

    //int direccion_fisica_real = entrada->direccion_fisica + offset;  // ✅ Dirección física real
    // log_info(loggerCpu, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %.*s", 
    //           pid, direccion_fisica_real, longitud, valor);
}

void leer_desde_cache(int pid, int cantidad, int direccion_logica) {
    int pagina = direccion_logica / tam_pagina;
    int offset = direccion_logica % tam_pagina;
    int direccion_fisica = traducir_direccion_logica_cpu(pid, direccion_logica);

    entrada_cache* entrada = consultar_cache(pid, pagina);

    if (!entrada) {
        int direccion_fisica_base = direccion_fisica - (direccion_fisica % tam_pagina);

        //log_info(loggerCpu, "CACHE MISS - Solicitando a Memoria: Dirección Física Base %d", direccion_fisica_base);
        char* contenido = pedir_pagina_completa_a_memoria(direccion_fisica_base, pid);

        if (!contenido) {
            //log_error(loggerCpu, "No se pudo obtener la página desde Memoria");
            return;
        }

        agregar_a_cache(pid, pagina, direccion_fisica_base, false);
        entrada = consultar_cache(pid, pagina);
        memcpy(entrada->contenido, contenido, tam_pagina);
        free(contenido);
    }

    char* resultado = malloc(cantidad + 1);
    memcpy(resultado, entrada->contenido + offset, cantidad);
    resultado[cantidad] = '\0';  // Cierro con \0 por las dudas

    bool esta_vacio = true;
    for (int i = 0; i < cantidad; i++) {
        if (resultado[i] != '\0') {
            esta_vacio = false;
            break;
        }
    }

    //int direccion_fisica_real = entrada->direccion_fisica + offset;

    if (esta_vacio) {
        //log_warning(loggerCpu, "READ vacío - PID %d - Dirección Física: %d - Cantidad: %d", pid, direccion_fisica_real, cantidad);
    } else {
        // log_error(loggerCpu, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %.*s",
        //           pid, direccion_fisica_real, cantidad, resultado);
    }

    free(resultado);
}

void enviar_pagina_a_memoria(int pid, int pagina, char* contenido) {
    int frame = obtener_frame_sin_tlb(pid, pagina);
    int direccion_fisica = frame * tam_pagina;
    log_info(loggerCpu, "PID: %d - Memory Update - Página: %d - Frame: %d", pid, pagina, frame);

    uint32_t longitud = tam_pagina;
    uint32_t size = sizeof(int) * 2 + sizeof(uint32_t) + longitud;

    void* buffer = malloc(size);
    int offset = 0;

    uint32_t op_code = REEMPLAZAR_PAGINA;
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);         // ✔️ Primero se manda el op_code

    memcpy(buffer + offset, &pid, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &direccion_fisica, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &longitud, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(buffer + offset, contenido, longitud);                 // ✔️ Copiás el contenido real

    send(conexionMemoria, &size, sizeof(uint32_t), 0);            // ✔️ Luego mandás el tamaño del paquete
    send(conexionMemoria, buffer, size, 0);                       // ✔️ Finalmente mandás el contenido

    free(buffer);

    //log_info(loggerCpu, "PID: %d - Página reemplazada - Página: %d - Frame: %d - Dirección física: %d - Tamaño: %u",
             //pid, pagina, frame, direccion_fisica, size);
}


char* pedir_pagina_completa_a_memoria(int direccion_fisica_base, int pid) {
    uint32_t op_code = PEDIR_PAGINA_COMPLETA;
    uint32_t size = sizeof(int);  // Solo le pasás la dirección física base

    //send(conexionMemoria, &pid, sizeof(int), 0);
    // Enviar código de operación
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);
    send(conexionMemoria, &pid, sizeof(int), 0);
    // Enviar tamaño del pedido (tamaño de la dirección física)
    send(conexionMemoria, &size, sizeof(uint32_t), 0);
    // Enviar la dirección física base
    send(conexionMemoria, &direccion_fisica_base, size, 0);

    // Recibir tamaño de la página
    uint32_t tamanio_recibido;
    if (recv(conexionMemoria, &tamanio_recibido, sizeof(uint32_t), 0) <= 0) {
        //log_error(loggerCpu, "Fallo al recibir tamaño de página desde Memoria");
        return NULL;
    }

    // Reservar buffer y recibir la página completa
    char* contenido = malloc(tamanio_recibido);
    if (recv(conexionMemoria, contenido, tamanio_recibido, 0) <= 0) {
        //log_error(loggerCpu, "Fallo al recibir contenido de página desde Memoria");
        free(contenido);
        return NULL;
    }

    //log_info(loggerCpu, "CACHE FETCH - Página completa traída desde Memoria: Dirección Física Base %d", direccion_fisica_base);

    return contenido;
}