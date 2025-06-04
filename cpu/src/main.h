#ifndef MAINH
#define MAINH

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include<utils/hello.h>



void *conectar_cpu_memoria(void *arg);
void *conectar_cpu_kernel_interrupt(void *arg);
void *conectar_cpu_kernel_dispatch(void *arg);
void enviar_pcb_a_kernel(int socket_kernel_dispatch, PCB* pcb, const char* motivo);
char* pedir_instruccion_a_memoria(int pid, int program_counter);
void ejecutar_ciclo_instruccion(PCB* pcb, int conexionKernelDispatch);
void realizar_read_en_memoria(int pid, int direccion_logica, int cantidad);
void realizar_write_en_memoria(int pid, int direccion_logica, const char* valor);
bool check_interrupt();
void ejecutar_ciclo_instruccion(int pid, int pc_inicial, int socket_kernel_dispatch);


#endif
