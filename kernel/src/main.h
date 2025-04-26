#ifndef MAIN_H_
#define MAIN_H_
#define ver "v1.0"

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include <utils/hello.h>
#include <pthread.h>
#include <semaphore.h>

ColaNew* colaNew;
ColaReady* colaReady;
sem_t semaforoColaNew;
sem_t semaforoSeLiberoMemoria;

// void leer_consola(t_log*);
void *conectar_kernel_memoria(void *arg);
hilo_servidor* inicializar_hilo_servidor(char* puerto,t_log* log);

void* planificacionLargoPlazoMemoria(void* arg);
SubColaNew* colaNewDequeue(ColaNew*);
void orderedInsertColaNew(ColaNew*,SubColaNew*);

void colaReadyEnqueue(ColaReady*,PCB);
#endif 
