#ifndef MAINH
#define MAINH

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include <utils/hello.h>

typedef struct {
    int pid;
    int program_counter;
} t_pedido_instruccion;

void conectar_cpu_memoria(voidarg);
void conectar_cpu_kernel_interrupt(voidarg);
void conectar_cpu_kernel_dispatch(voidarg);
void enviar_pcb_a_kernel(int socket_kernel_dispatch, PCB* pcb, const char* motivo)
char* pedir_instruccion_a_memoria(int pid, int program_counter);
void ejecutar_ciclo_instruccion(PCB* pcb, int socket_kernel_dispatch);


#endif
