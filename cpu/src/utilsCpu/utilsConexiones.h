#ifndef UTILS_CONEXIONES_H
#define UTILS_CONEXIONES_H

#include "../main.h"
// Conexiones modulos

void *conectar_cpu_memoria(void *arg);
void *conectar_cpu_kernel_interrupt(void *arg);
void *conectar_cpu_kernel_dispatch(void *arg);

#endif 