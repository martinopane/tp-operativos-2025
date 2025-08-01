#include "utilsTlb.h"
#include "../main.h"


void inicializar_tlb(t_config* config) {
    entradas_tlb = config_get_int_value(config, "ENTRADAS_TLB");
    algoritmo_reemplazo = strdup(config_get_string_value(config, "REEMPLAZO_TLB")); // "FIFO" o "LRU"

    if (entradas_tlb > 0) {
        tlb = list_create();
        //log_info(loggerCpu, "TLB habilitada - Entradas: %d - Algoritmo: %s", entradas_tlb, algoritmo_reemplazo);
    } else {
        tlb = NULL;
        //log_info(loggerCpu, "TLB deshabilitada.");
    }
}

int consultar_tlb(int pid, int pagina) {
    if (tlb == NULL) return -1;  // TLB deshabilitada

    for (int i = 0; i < list_size(tlb); i++) {
        entrada_tlb* entrada = list_get(tlb, i);
        if (entrada->pid == pid && entrada->pagina == pagina) {
            log_info(loggerCpu, "TLB HIT - PID: %d - Página: %d", pid, pagina);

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
    uint32_t op_code = TRADUCIR_PAGINA;

    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);
    send(conexionMemoria, &pid, sizeof(int), 0);
    send(conexionMemoria, &pagina, sizeof(int), 0);
    //log_trace(loggerCpu,"pedi traduccion a memoria");
    contador_traducciones++;
    int frame;
    if (recv(conexionMemoria, &frame, sizeof(int), 0) <= 0) {
        //log_error(loggerCpu, "Fallo al recibir frame desde Memoria");
        return -1;
    }

    log_info(loggerCpu, "PID: %d - OBTENER MARCO - Página: %d - Marco: %d", pid, pagina, frame);

    if (entradas_tlb > 0) {
        agregar_a_tlb(pid, pagina, frame);
    }

    return frame;
}

int obtener_frame_sin_tlb(int pid, int pagina) {
    uint32_t op_code = TRADUCIR_PAGINA;
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);
    send(conexionMemoria, &pid, sizeof(int), 0);
    send(conexionMemoria, &pagina, sizeof(int), 0);
    //log_trace(loggerCpu,"pedi traduccion a memoria");
    contador_traducciones++;
    int frame;
    if (recv(conexionMemoria, &frame, sizeof(int), 0) <= 0) {
        //log_error(loggerCpu, "Fallo al recibir frame desde Memoria");
        return -1;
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
        } 
        else if (strcmp(algoritmo_reemplazo, "LRU") == 0) {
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

        //printf("VÍCTIMA TLB - PID: %d - Página: %d - Marco: %d\n",
               //victima->pid, victima->pagina, victima->marco);

        free(victima);
        list_add(tlb, nueva);
    }

    //log_info(loggerCpu, "TLB AGREGAR - PID: %d - Página: %d - Marco: %d", pid, pagina, marco);
}

void eliminar_entradas_tlb_de_pid(int pid) {
    if (tlb == NULL) return;

    for (int i = 0; i < list_size(tlb);) {
        entrada_tlb* entrada = list_get(tlb, i);
        if (entrada->pid == pid) {
            entrada_tlb* victima = list_remove(tlb, i);
            //log_info(loggerCpu, "TLB LIMPIAR - Entrada eliminada para PID: %d - VICTIMA: %d", pid, victima->pagina);
            free(victima);
        } else {
            i++; // solo incrementamos si no eliminamos
        }
    }
}

void vaciar_tlb() {
    if (tlb == NULL) return;

    list_destroy_and_destroy_elements(tlb, free);
    tlb = list_create();
    //log_info(loggerCpu, "TLB vaciada completamente");
}

int traducir_direccion_logica_cpu(int pid, int direccion_logica) {
    int offset = direccion_logica % tam_pagina;        // el offset se calcula localmente
    int pagina = direccion_logica / tam_pagina;        // solo para TLB
    int marco;

    //log_info(loggerCpu, "PID %d - Traducción lógica: Dirección %d → Página %d, Offset %d",
             //pid, direccion_logica, pagina, offset);

    // Paso 1: Consultar TLB
    marco = consultar_tlb(pid, pagina);

    // Paso 2: TLB Miss → consultamos a Memoria
    if (marco == -1) {
        marco = obtener_frame(pid, pagina);  // ahora se manda la dirección lógica entera
        if (marco == -1) {
            //log_error(loggerCpu, "Fallo en la traducción para PID %d", pid);
            return -1;
        }
        // Si no hay TLB, igual se sigue sin agregar nada
    }

    // Paso 3: Combinar marco con offset
    int direccion_fisica = marco * tam_pagina + offset;

    //log_info(loggerCpu, "PID %d - Dirección física resultante: %d", pid, direccion_fisica);
    return direccion_fisica;
}

uint64_t obtener_timestamp() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000 + tv.tv_usec; // microsegundos
}

void obtener_tamanio_pagina_desde_memoria() {
    uint32_t op_code = PEDIR_TAMANIO_PAGINA;
    send(conexionMemoria, &op_code, sizeof(uint32_t), 0);

    if (recv(conexionMemoria, &tam_pagina, sizeof(uint32_t), 0) <= 0) {
        //log_error(loggerCpu, "No se pudo recibir el tamaño de página desde Memoria.");
        exit(EXIT_FAILURE);
    }

    //og_info(loggerCpu, "Tamaño de página recibido desde Memoria: %d bytes", tam_pagina);
}