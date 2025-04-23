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

//definiciones para PCB
typedef struct 
{
    estado *estado;
    listaEstado *siguiente;
}listaEstado;

typedef enum 
{
    READY,EXIT
}estado;


typedef struct 
{
    int PID;
    int *PC;
    listaEstado *ME; //! debe ser una lista de estado
    int MT[2]; //! ver si agregamos mas estados
}PCB;

//-------------------------------------------------------------------------------------------------------
//CREACION DEL NEW

typedef struct
{
    PCB datoPCB;
    colaNew *siguiente;
}colaNew;

typedef struct 
{
    colaNew *primero;
    colaNew *ultimo;
}ColaNew;

void queue(ColaNew *cola, PCB nuevoPCB);
PCB dequeue(ColaNew *cola);

/*=======================================================================================================*/


#endif 
