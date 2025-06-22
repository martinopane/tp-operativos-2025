#ifndef MAINH
#define MAINH

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include<utils/hello.h>

typedef struct {
    int pid;
    int pagina;
    int marco;
    // campos opcionales:
    uint64_t timestamp; // para LRU
} entrada_tlb;

t_list* tlb;
int entradas_tlb;
char* algoritmo_reemplazo;

// Conexiones modulos

void conectar_cpu_memoria(voidarg);
void conectar_cpu_kernel_interrupt(voidarg);
void conectar_cpu_kernel_dispatch(voidarg);



// Ciclo de instruccion

char* pedir_instruccion_a_memoria(int pid, int program_counter);
void realizar_read_en_memoria(int pid, int direccion_logica, int cantidad);
void realizar_write_en_memoria(int pid, int direccion_logica, const char* valor);
bool check_interrupt();
void ejecutar_ciclo_instruccion(int pid, int pc_inicial, int socket_kernel_dispatch);
void enviar_pid_pc_motivo(int socket, int pid, int pc, const char* motivo);
void manejar_syscall_io(int socket_kernel_dispatch, int pid, int pc, const char* instruccion);
void manejar_syscall_init_proc(int socket_kernel_dispatch, int pid, int pc, const char* instruccion);


// Funciones del TLB

void inicializar_tlb(t_config* config);
int consultar_tlb(int pid, int pagina)
void agregar_a_tlb(int pid, int pagina, int marco);
void eliminar_entradas_tlb_de_pid(int pid);
void vaciar_tlb();

#endif
