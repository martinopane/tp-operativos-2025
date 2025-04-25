#ifndef MAINH
#define MAINH

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include <utils/hello.h>

void conectar_cpu_memoria(voidarg);
void conectar_cpu_kernel_interrupt(voidarg);
void conectar_cpu_kernel_dispatch(voidarg);
void enviar_pcb_a_kernel(int socket_kernel_dispatch, PCB* pcb, const char* motivo)
// void leer_consola(t_log*);


#endif
