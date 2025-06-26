#ifndef MAIN_H_
#define MAIN_H_
#define ver "v1.0"

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include <commons/collections/queue.h>
#include<readline/readline.h>
#include <utils/hello.h>
#include <pthread.h>
#include <semaphore.h>
#include "utils/logsMinimos.h"

extern ColaNew* colaRecienIngresados; 
extern sem_t semaforoColaRecienIngresados;
extern sem_t mutexRecienIngresados;

extern ColaNew* colaNew;
extern sem_t semaforoColaNew;
extern sem_t mutexNew;

extern ColaReady* colaReady;
extern sem_t semaforoColaReady;
extern sem_t mutexReady;

extern t_queue* colaSuspReady;
extern sem_t semaforoSuspReady;
extern sem_t mutexSuspReady;

extern ColaExit* colaExit;
extern sem_t semaforoColaExit;
extern sem_t mutexExit;

extern sem_t semaforoSeLiberoMemoria;

extern int rafagaEstimadaInicial;
extern char* protocoloNew;
extern char* protocoloReady;
extern char* IPMemoria;
extern char* puertoMemoria;
extern char* puertoDispatch;
extern char* puertoInterrupt;
extern t_log_level logLevel;

extern int contadorPID;

extern ListaInterrupt* listaDeInterrupt;
extern sem_t mutexInterrupt;
typedef struct 
{
    int socketDispatch;
    Interrupt* datosInterrupt;
}CortoPlazo;

typedef struct 
{
    char* IP;
    char* PUERTO;
    t_log_level logLevel;
}LiberarPCB;

void mandarPCBALiberar(char*,char*,int PID);
int preguntarEspacioMemoria(Proceso*,char*,char*);
MandarCPU mandarACPU(PCB pcb,int socketDispatch);
PCB inicializarPCB(int estimacionInicial, Proceso*);
void freePCB(PCB);
void insertarEnReady(void (*estrategia)(ColaReady*, PCB), Proceso* proceso);
void* recienIngresados(void* arg);

// void leer_consola(t_log*);
void *conectar_kernel_memoria(void *arg);
hilo_servidor* inicializar_hilo_servidor(char* puerto,t_log* log);
void* funcion_servidorCPU(void* arg);

void* planificacionLargoPlazoMemoria(void* arg);
void* planificacionLargoPlazoLiberar(void* arg);
void* planificaionCortoPlazo(void* arg);

ColaNew* getColaNew();
void colaNewEnqueue(ColaNew*,Proceso*);
Proceso* colaNewDequeue(ColaNew*);
void orderedInsertColaNew(ColaNew*,Proceso*);
void ponerPrimero(ColaNew* colaNew, Proceso* proceso);

ColaReady* getColaReady();
void colaReadyEnqueue(ColaReady*,PCB);
PCB colaReadyDequeue(ColaReady*);
void orderedInsertColaReady(ColaReady*, PCB);

ColaExit* getColaExit();
void colaExitEnqueue(ColaExit*,PCB);
PCB colaExitDequeue(ColaExit*);

void aniadirLista(ListaInterrupt** listaDeInterrupt, Interrupt* interrupt);

Proceso* recibirParametrosINIT_PROC();
void init_proc(Proceso* proceso);
void DUMP_MEMORY(PCB*);
MandarCPU mandarACPUInterrupt(PCB pcb,int socketDispatch, Interrupt* datosInterrupt);
void recibirParametrosIO();
void* hiloInterrupt(void*);

void imprimir_proceso(Proceso* p);

#endif 
