
#ifndef UTILS_TLB_H
#define UTILS_TLB_H

#include "../main.h"
// Funciones del TLB
int obtener_frame(int pid, int pagina);
void inicializar_tlb(t_config* config);
int consultar_tlb(int pid, int pagina);
void agregar_a_tlb(int pid, int pagina, int marco);
void eliminar_entradas_tlb_de_pid(int pid);
void vaciar_tlb();
int obtener_frame_sin_tlb(int pid, int pagina);
int traducir_direccion_logica_cpu(int pid, int direccion_logica);
uint64_t obtener_timestamp();
void obtener_tamanio_pagina_desde_memoria();

#endif