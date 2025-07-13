#include <utils/hello.h>
#include "main.h"
#define ver "v1.0"

void mandarPCBALiberar(char*,char*,int PID);
int preguntarEspacioMemoria(Proceso*,char*,char*,char* conectionType);
void* recienIngresados(void* arg);
void* planificacionLargoPlazoMemoria(void* arg);
void* planificacionLargoPlazoLiberar(void* arg);
void largoPlazoFIFO(void (*estrategiaDeEncolado)(ColaReady*, PCB*));
void largoPlazoPMCP(void (*estrategiaDeEncolado)(ColaReady*, PCB*));
void largoPlazoSuspReady(void (*estrategiaDeEncolado)(ColaReady*, PCB*));
void insertarEnReady(void (*estrategia)(ColaReady*, PCB*), Proceso* proceso);