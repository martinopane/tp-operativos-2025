#ifndef UTILS_HELLO_H_
#define UTILS_HELLO_H_

#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include<signal.h>
#include<unistd.h>
#include<sys/socket.h>
#include<netdb.h>
#include<string.h>
#include<commons/log.h>
#include<commons/config.h>
#include<commons/collections/list.h>
#include<assert.h>
#include <readline/readline.h>

extern t_log * logger;
typedef enum
{
	MENSAJE,
	PAQUETE
}op_code;

typedef struct
{
	int size;
	void* stream;
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;

typedef struct {
    int cliente_fd;
    t_log* logger;
	char* version;
} datos_atender_cliente;

typedef struct {
    char* PUERTO;
    t_log* logger;
} hilo_servidor;

typedef struct{
	char identificador [20];
	char conexionType [20];
	char version [20];
	long timestamp;
} handshake;

//PCB===================================================================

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
//PCB===============================================================================

int mandarHandshake(char*,char*,char*,int);
handshake* recibirHandshake(int,char*);

void* recibir_buffer(int*, int);

int iniciar_servidor(char *, t_log*);
int esperar_cliente(int, t_log*);
t_list* recibir_paquete(int);
void recibir_mensaje(int);
int recibir_operacion(int);

int crear_conexion(char* ip, char* puerto);
void enviar_mensaje(char* mensaje, int socket_cliente);
t_paquete* crear_paquete(void);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void liberar_conexion(int socket_cliente);
void eliminar_paquete(t_paquete* paquete);

void paquete(int);
t_log* iniciar_logger(char* nombreArchivo, char* nombreLogger);
t_config* iniciar_config(char* direccionArchivo);
void* atender_cliente(void* arg);
void iterator(char* value);
void terminar_programa(int conexion, t_log* logger, t_config* config);

void* funcion_servidor(void* arg);
#endif
