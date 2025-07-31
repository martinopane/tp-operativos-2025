#ifndef MAINH
#define MAINH
#define TRADUCIR_PAGINA 50
#define PEDIR_INSTRUCCION 1
#define READ 2
#define WRITE 3
#define ESPERAR_PROCESO 4
#define PEDIR_TAMANIO_PAGINA 5
#define REEMPLAZAR_PAGINA 6
#define PEDIR_PAGINA_COMPLETA 7
#define ver "v1.0"

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <readline/readline.h>
#include <utils/hello.h>
#include <utilsCpu/utilsCache.h>
#include <utilsCpu/utilsCiclo.h>
#include <utilsCpu/utilsConexiones.h>
#include <utilsCpu/utilsTlb.h>

extern int contador_traducciones;
extern int conexionMemoria;
extern int conexionKernelDispatch;
extern int conexionKernelInterrupt;
extern t_log* loggerCpu;
extern t_config* configCpu;
extern t_list* tlb;
extern int entradas_tlb;
extern char* algoritmo_reemplazo;

extern t_list* cache;
extern int entradas_cache;
extern int tam_pagina;

extern char* algoritmo_cache;
extern int retardo_cache;
extern int puntero_cache;

#endif