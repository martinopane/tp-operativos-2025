#ifndef UTILS_HELLO_H_
#define UTILS_HELLO_H_
#define READ 2
#define WRITE 3
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include<signal.h>
#include<unistd.h>
#include<sys/socket.h>
#include<netdb.h>
#include<string.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include <commons/temporal.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>
#include<commons/collections/dictionary.h>
#include <commons/string.h>
#include<assert.h>
#include <readline/readline.h>
#include <math.h>
#include <sys/time.h>
#include <semaphore.h>

typedef struct {
    int pid;
    int program_counter;
} t_pedido_instruccion;

typedef struct {
    int pid;
    int direccion_fisica;
    int cantidad;
} t_pedido_read;

typedef struct {
    int pid;
    int direccion_logica;
    char* valor; // cadena dinámica, por eso la vas a serializar a mano
} t_pedido_write;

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

typedef struct{
	char identificador [20];
	char conexionType [20];
	char version [20];
	long timestamp;
} handshake;
typedef struct {
    int cliente_fd;
    t_log* logger;
	char* version;
    handshake* saludo;
} datos_atender_cliente;

typedef struct {
    int server_fd;
    char* version;
    char* tipo_modulo; // ← nuevo campo: "CPU" o "KERNEL"
} datos_escucha_servidor;

typedef struct {
    char* PUERTO;
    t_log* logger;
} hilo_servidor;


//KERNEL MEMORIA CONEXION===========================================================

typedef struct 
{
    char* path;
    long tamanio;
    int PID;
}Proceso;

void* serializar_proceso(Proceso* p, uint32_t* bytes);
Proceso* deserializar_proceso(void* buffer, uint32_t);
void recivir_proceso(int socket, Proceso* Proceso);
void destruir_proceso(Proceso* proceso);

typedef struct SubColaNew {
    struct SubColaNew *siguiente; // ✅ puntero a sí misma
    Proceso* proceso;
} SubColaNew;

typedef struct 
{
    SubColaNew *primero;
    SubColaNew *ultimo;
}ColaNew;

typedef struct{
    char* PUERTO;
    char* IP;
} ProcesoReady;

//PCB===================================================================
typedef enum {
    NEW, READY, SUSP, BLOCK, EXEC, EXIT
} estado;

const char* nombre_estado(estado est);

typedef struct {
    int PID;
    int PC;
    t_temporal* MT[6];
    int ME[6];
    estado estadoActual;
    float rafagaEstimada;
    Proceso* proceso;
    t_temporal* tiempoEjecucionCPU;
} PCB;
//PCB===============================================================================

typedef struct SubColaExit{

    PCB* datoPCB;
    struct SubColaExit *siguiente; // ✅ puntero a sí misma
}SubColaExit;

typedef struct 
{
    SubColaExit *primero;
    SubColaExit *ultimo;
}ColaExit;

typedef struct SubColaSuspReady{
    PCB* datoPCB;
    struct SubColaSuspReady *siguiente;
}SubColaSuspReady;

typedef struct ColaSuspReady
{
    SubColaSuspReady *primero;
    SubColaSuspReady *ultimo;
}ColaSuspReady;

typedef struct SubColaSuspBlocked{
    PCB* datoPCB;
    struct SubColaSuspBlocked *siguiente;
}SubColaSuspBlocked;

typedef struct 
{
    SubColaSuspBlocked *primero;
    SubColaSuspBlocked *ultimo;
}ColaSuspBlocked;


typedef struct SubColaBlocked{
    PCB* datoPCB;
    struct SubColaBlocked *siguiente;
}SubColaBlocked;

typedef struct
{
    SubColaBlocked *primero;
    SubColaBlocked *ultimo;
}ColaBlocked;


//KERNEL MEMORIA CONEXION===========================================================

//KERNEL CPU CONEXION===========================================================
typedef struct {
    int pid;
    int pagina;
    int marco;
    uint64_t timestamp;
} entrada_tlb;

typedef struct {
    int pid;
    int pagina;
    char* contenido;           
    bool bit_modificado;       
    bool bit_uso;
} entrada_cache;
typedef struct{
    char* nombreCPU;
    PCB* pcbEjecutandose;
    int socketInterrupt;
    bool inProcess;
}Interrupt;
typedef struct ListaInterrupt {
    Interrupt* datosInterrupt;
    struct ListaInterrupt* sig;
} ListaInterrupt;

typedef struct {
    char* logLevel;
    char* PUERTODISPATCH;
    char* PUERTOINTERRUPT;
    
} hilo_servidorCPU;

typedef struct SubColaReady{

    PCB* datoPCB;
    struct SubColaReady *siguiente; // ✅ puntero a sí misma
}SubColaReady;

typedef struct 
{
    SubColaReady *primero;
    SubColaReady *ultimo;
}ColaReady;

typedef struct
{
    PCB* pcb;
    char motivo[20];
}MandarCPU;

//KERNEL CPU CONEXION===========================================================

PCB* deserializar_pcb(void* stream);
void* serializar_pcb(PCB* pcb, int* bytes);
//void destruir_lista_estado(listaEstado* lista);
void destruir_pcb(PCB* pcb);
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

//*IO
typedef struct{
    PCB *pcb;
    uint32_t tiempo_uso_IO;
}t_info_IO;

//*IO desde Kernel

typedef struct{
    int socketCLiente;
    t_queue *peticiones;
    t_info_IO *peticionActual;
    sem_t semaforoPeticiones;
    sem_t mutex;
}nodoIO;

/**
 * Estructura que recibira kernel, para agregar a la cola la nueva interrupcion al IO pedido
 * @param peticion contiene los datos para la interrupcion
 * @param nombreIO nombre del dispositivo
*/
typedef struct 
{
    char nombreIO[20];
    t_info_IO *peticion;
}datosSyscallIO;


#endif



