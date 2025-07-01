#ifndef UTILS_CICLO_H
#define UTILS_CICLO_H

#include "../main.h"

// Ciclo de instruccion

char* pedir_instruccion_a_memoria(int pid, int program_counter);
void realizar_read_en_memoria(int pid, int direccion_logica, int cantidad);
void realizar_write_en_memoria(int pid, int direccion_logica, const char* valor);
bool check_interrupt();
void ejecutar_ciclo_instruccion(int pid, int pc_inicial, int socket_kernel_dispatch);
void enviar_pid_pc_motivo(int socket, int pid, int pc, const char* motivo);
void manejar_syscall_io(int socket_kernel_dispatch, int pid, int pc, const char* instruccion);
void manejar_syscall_init_proc(int socket_kernel_dispatch, int pid, int pc, const char* instruccion);

#endif 