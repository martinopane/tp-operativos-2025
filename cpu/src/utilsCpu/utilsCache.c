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
        log_info(   loggerCpu, "Caché habilitada - Entradas: %d - Algoritmo: %s", entradas_cache, algoritmo_cache);
    } else {
        cache = NULL;
        log_info(loggerCpu, "Caché deshabilitada.");
    }
}


void reemplazar_entrada_cache(entrada_cache* nueva) {
    int vueltas = 0;
    int reemplazo_realizado = 0;

    if (strcmp(algoritmo_cache, "CLOCK") == 0) {
        int entradas = entradas_cache;
        int contador = 0;

        while (contador < entradas * 2) { // dar hasta 2 vueltas completas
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
        // Fase 1: uso=0 y modificado=0
        for (int i = 0; i < entradas_cache; i++) {
            entrada_cache* e = list_get(cache, puntero_cache);
            if (!e->bit_uso && !e->bit_modificado) {
                liberar_entrada_cache(e);
                list_replace(cache, puntero_cache, nueva);
                reemplazo_realizado = 1;
                break;
            }
            puntero_cache = (puntero_cache + 1) % entradas_cache;
        }

        // Fase 2: uso=0 y modificado=1
        if (!reemplazo_realizado) {
            for (int i = 0; i < entradas_cache; i++) {
                entrada_cache* e = list_get(cache, puntero_cache);
                if (!e->bit_uso && e->bit_modificado) {
                    liberar_entrada_cache(e);
                    list_replace(cache, puntero_cache, nueva);
                    reemplazo_realizado = 1;
                    break;
                }
                e->bit_uso = false;
                puntero_cache = (puntero_cache + 1) % entradas_cache;
            }
        }
    }

    if (!reemplazo_realizado) {
        log_error(loggerCpu, "No se pudo realizar reemplazo en caché");
    }
}

void liberar_entrada_cache(entrada_cache* e) {
    if (e->bit_modificado) {
    log_info(loggerCpu, "CACHE EVICT - Página modificada. Enviando a Memoria: PID %d - Página %d", e->pid, e->pagina);
    enviar_pagina_a_memoria(e->pid, e->pagina, e->contenido); // ✴️ tenés que implementar esta función
    }
    else{
        printf("Pagina eliminada de cache: PID %d - Página %d", e->pid, e->pagina);
    }
    free(e->contenido);
    free(e);
}

void agregar_a_cache(int pid, int pagina, int marco, bool modificado) {
    if (cache == NULL) return;

    entrada_cache* nueva = malloc(sizeof(entrada_cache));
    nueva->pid = pid;
    nueva->pagina = pagina;
    nueva->contenido = calloc(1, tam_pagina);  // Se inicializa vacía (¡esto es clave!)
    nueva->bit_uso = true;
    nueva->bit_modificado = modificado;

    if (list_size(cache) < entradas_cache) {
        list_add(cache, nueva);
    } else {
        reemplazar_entrada_cache(nueva);  
    }

    log_trace(loggerCpu, "CACHE ADD - PID: %d - Página: %d", pid, pagina);
}

entrada_cache* consultar_cache(int pid, int pagina) {
    if (cache == NULL) return NULL;

    for (int i = 0; i < list_size(cache); i++) {
        entrada_cache* entrada = list_get(cache, i);
        if (entrada->pid == pid && entrada->pagina == pagina) {
            entrada->bit_uso = true;
            log_trace(loggerCpu, "CACHE HIT - PID: %d - Página: %d", pid, pagina);
            return entrada;
        }
    }

    log_trace(loggerCpu, "CACHE MISS - PID: %d - Página: %d", pid, pagina);
    return NULL;
}


void escribir_en_cache(int pid, int direccion_logica, const char* valor) {
    int pagina = direccion_logica / tam_pagina;
    int offset = direccion_logica % tam_pagina;
    int longitud = strlen(valor) + 1;

    if (offset + longitud > tam_pagina) {
        log_error(loggerCpu, "WRITE inválido: el valor excede los límites de la página");
        return;
    }

    entrada_cache* entrada = consultar_cache(pid, pagina);

    if (!entrada) {
        // MISS: hay que pedir la página
        char* contenido = pedir_pagina_completa_a_memoria(pid, pagina);
        if (!contenido) {
            log_error(loggerCpu, "No se pudo obtener la página de Memoria");
            return;
        }

        agregar_a_cache(pid, pagina, -1, false);
        entrada = consultar_cache(pid, pagina);
        memcpy(entrada->contenido, contenido, tam_pagina);
        free(contenido);
    }

    memcpy(entrada->contenido + offset, valor, longitud);
    entrada->bit_modificado = true;
    entrada->bit_uso = true;
    int direccion_fisica = entrada->pagina * tam_pagina + offset;
    log_trace (loggerCpu, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s",pid, direccion_fisica, valor);
}

void leer_desde_cache(int pid, int pagina, int offset, int cantidad, int direccion_fisica) {
    entrada_cache* entrada = consultar_cache(pid, pagina);

    if (!entrada) {
        log_info(loggerCpu, "CACHE MISS - Solicitando a Memoria: PID %d - Página %d", pid, pagina);
        char* contenido = pedir_pagina_completa_a_memoria(pid, pagina);
        if (!contenido) {
            log_error(loggerCpu, "No se pudo obtener la página desde Memoria");
            return;
        }

        entrada = malloc(sizeof(entrada_cache));
        entrada->pid = pid;
        entrada->pagina = pagina;
        entrada->contenido = contenido;
        entrada->bit_modificado = false;
        entrada->bit_uso = true;

        if (list_size(cache) < entradas_cache) {
            list_add(cache, entrada);
        } else {
            reemplazar_entrada_cache(entrada);
        }
    }

    char* resultado = malloc(cantidad + 1);
    memcpy(resultado, entrada->contenido + offset, cantidad);
    resultado[cantidad] = '\0';

    bool esta_vacio = true;
    for (int i = 0; i < cantidad; i++) {
        if (resultado[i] != '\0') {
            esta_vacio = false;
            break;
        }
    }

    if (esta_vacio) {
        log_warning(loggerCpu, "READ vacío - PID %d - Dirección Física: %d - Cantidad: %d", pid, direccion_fisica, cantidad);
    } else {
        log_trace(loggerCpu, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %.*s",
                  pid, direccion_fisica, cantidad, resultado);
    }

    free(resultado);
}

void enviar_pagina_a_memoria(int pid, int pagina, char* contenido) {
    int direccion_logica = pagina * tam_pagina;
    int frame = obtener_frame_sin_tlb(pid, pagina);
    
    uint32_t longitud = tam_pagina; // Enviamos la página completa
    uint32_t size = sizeof(int) * 2 + sizeof(uint32_t) + longitud;

    void* buffer = malloc(size);
    int offset = 0;

    uint32_t op_code = WRITE;
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);

    memcpy(buffer + offset, &pid, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &direccion_logica, sizeof(int));
    offset += sizeof(int);

    memcpy(buffer + offset, &longitud, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(buffer + offset, contenido, longitud);

    send(conexionMemoria, &size, sizeof(uint32_t), 0);
    send(conexionMemoria, buffer, size, 0);

    free(buffer);
    
    log_info(loggerCpu, "PID: %d - Memory Update - Página: %d - Frame: %d", pid, pagina, frame);
}

char* pedir_pagina_completa_a_memoria(int pid, int pagina) {
    int direccion_logica = pagina * tam_pagina;

    t_pedido_read pedido;
    pedido.pid = pid;
    pedido.direccion_fisica = direccion_logica;
    pedido.cantidad = tam_pagina;

    uint32_t size = sizeof(t_pedido_read);
    void* buffer = malloc(size);
    memcpy(buffer, &pedido, size);

    uint32_t op_code = READ;
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);
    send(conexionMemoria, &size, sizeof(uint32_t), 0);
    send(conexionMemoria, buffer, size, 0);
    free(buffer);

    uint32_t tamanio_recibido;
    if (recv(conexionMemoria, &tamanio_recibido, sizeof(uint32_t), 0) <= 0) {
        log_error(loggerCpu, "Fallo al recibir tamaño de página desde Memoria");
        return NULL;
    }

    char* contenido = malloc(tamanio_recibido);
    if (recv(conexionMemoria, contenido, tamanio_recibido, 0) <= 0) {
        log_error(loggerCpu, "Fallo al recibir contenido de página desde Memoria");
        free(contenido);
        return NULL;
    }

    log_info(loggerCpu, "CACHE FETCH - Página traída desde Memoria: PID %d - Página %d", pid, pagina);

    return contenido;
}