#ifndef MAIN_H_
#define MAIN_H_
#define ver "v1.0"

#include<stdio.h>
#include<stdlib.h>
#include<readline/readline.h>
#include <utils/hello.h>
#include <pthread.h>
#include <inttypes.h>
#include "utils/logs/logsMinimos.h"
#include "utils/colas/utilsColas.h"
#include "utils/cortoPlazo/cortoPlazo.h"
#include "utils/largoPlazo/largoPlazo.h"
#include "utils/medianoPlazo/medianoPlazo.h"
#include "utils/IO/manejoIO.h"
#include <commons/collections/list.h>
#include <semaphore.h>

extern bool suspReadyVacio;
extern sem_t esperandoLargoPlazo;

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
extern sem_t esperaInterrupt;

extern t_list* listaBlocked;
extern pthread_mutex_t elementosEnBlocked;
extern sem_t mutexBlocked;

extern float rafagaEstimadaInicial;
extern char* protocoloNew;
extern char* protocoloReady;
extern char* IPMemoria;
extern char* puertoMemoria;
extern char* puertoDispatch;
extern char* puertoInterrupt;
extern char* puertoIO;
extern float alfaRafaga;
extern t_log_level logLevel;

extern int contadorPID;

extern ListaInterrupt* listaDeInterrupt;
extern sem_t mutexInterrupt;
extern t_dictionary* dispositivoIO;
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



PCB* inicializarPCB(int estimacionInicial, Proceso*);
void freePCB(PCB*);


// void leer_consola(t_log*);
void *conectar_kernel_memoria(void *arg);
hilo_servidor* inicializar_hilo_servidor(char* puerto,t_log* log);
void* funcion_servidorCPU(void* arg);
void* funcion_servidorIO(void*);

void imprimir_proceso(Proceso* p);

#endif 
