#ifndef UTILS_CACHE_H
#define UTILS_CACHE_H
#include "../main.h"

void inicializar_cache(t_config* config);
void reemplazar_entrada_cache(entrada_cache* nueva);
void liberar_entrada_cache(entrada_cache* e);
void escribir_en_cache(int pid, int direccion_logica, const char* valor);
void leer_desde_cache(int pid, int pagina, int offset, int cantidad, int direccion_fisica);
void agregar_a_cache(int pid, int pagina, int marco, bool modificado);
entrada_cache* consultar_cache(int pid, int pagina);
char* pedir_pagina_completa_a_memoria(int pid, int pagina);
void enviar_pagina_a_memoria(int pid, int pagina, char* contenido);

#endif