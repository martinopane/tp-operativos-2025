#ifndef LOGGER_PROCESO_H
#define LOGGER_PROCESO_H

#include <commons/log.h>
#include "main.h"
#define ver "v1.0"


void syscallRecibida(PCB* pcb, char* syscallName);
void creacionDeProceso(Proceso proceso);
void cambioDeEstado(PCB* pcb, estado proxEstado);
void motivoDeBloqueo(PCB* pcb, char* dispositivoIO);
void finDeIO(PCB* pcb);
void desalojoCPU(PCB* pcb);
void finDeProceso(PCB* pcb);
void mostrarMetricasDeEstado(t_log* logger, PCB* pcb);

#endif