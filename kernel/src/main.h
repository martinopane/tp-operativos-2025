#ifndef MAIN_H_
#define MAIN_H_

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include <utils/hello.h>
#include <pthread.h>

// void leer_consola(t_log*);
void *conectar_kernel_memoria(void *arg);
hilo_servidor* inicializar_hilo_servidor(char* puerto,t_log* log);

void queue(ColaNew *cola, PCB nuevoPCB,Proceso nuevoProceso);
PCB dequeue(ColaNew *cola);

#endif 
