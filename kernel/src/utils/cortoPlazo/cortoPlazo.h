#include <utils/hello.h>
#include "main.h"
#define ver "v1.0"

void* planificaionCortoPlazo(void* arg);
MandarCPU mandarACPU(PCB* pcb,int socketDispatch);
MandarCPU mandarACPUInterrupt(PCB* pcb,int socketDispatch, Interrupt* datosInterrupt);
void* hiloInterrupt(void*);
void init_proc(Proceso* proceso);
datosSyscallIO recibirParametrosIO(int socket, PCB* pcb);
Proceso* recibirParametrosINIT_PROC(int socket);
void INTERRUPCION_IO(datosSyscallIO datos);
void DUMP_MEMORY(PCB*);
void calculoEstimadoRafaga(PCB*);