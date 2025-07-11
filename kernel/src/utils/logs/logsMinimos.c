#include "logsMinimos.h"

void syscallRecibida(PCB* pcb, char* syscallName){

    t_log* log = log_create("kernel.log","loggerSyscall",1,logLevel);

    log_trace(log,"## (%d) - Solicitó syscall: %s", pcb->PID, syscallName);

    log_destroy(log);
}

void creacionDeProceso(Proceso proceso){

    t_log* log = log_create("kernel.log","loggerCrearProceso",1,logLevel);

    log_trace(log,"1er log");
    log_trace(log,"## (%d) Se crea el proceso - Estado: NEW", proceso.PID);
    log_trace(log,"2do log");

    log_destroy(log);
}

void cambioDeEstado(PCB* pcb, estado proxEstado){

    printf("El estado actual antes de cambiar: "); fflush(stdout);
    printf(nombre_estado(pcb->estadoActual));fflush(stdout);

    temporal_stop(pcb->MT[pcb->estadoActual]);

    t_log* log = log_create("kernel.log","loggerCambioEstado",1,logLevel);
    
    log_trace(log, "## (%d) Pasa del estado %s al estado %s", pcb->PID, nombre_estado(pcb->estadoActual), nombre_estado(proxEstado));
    pcb->estadoActual = proxEstado;
    pcb->ME[proxEstado]++;

    log_destroy(log);

    temporal_resume(pcb->MT[proxEstado]);
}

void motivoDeBloqueo(PCB* pcb, char* dispositivoIO){

    t_log* log = log_create("kernel.log","loggerMotivoBLoqueo",1,logLevel);

    log_trace(log, "## (%d) - Bloqueado por IO: %s", pcb->PID, dispositivoIO);

    log_destroy(log);
}

void finDeIO(PCB* pcb){

    t_log* log = log_create("kernel.log","loggerFinIO",1,logLevel);

    log_trace(log, "## (%d) finalizó IO y pasa a READY", pcb->PID);

    log_destroy(log);
}

void desalojoCPU(PCB* pcb){

    t_log* log = log_create("kernel.log","loggerDesalojo",1,logLevel);

    log_trace(log, "## (%d) - Desalojado por algoritmo SJF/SRT", pcb->PID);

    log_destroy(log);
}

void finDeProceso(PCB* pcb){

    t_log* log = log_create("kernel.log","loggerFinProceso",1,logLevel);

    log_trace(log, "## (%d) - Finaliza el proceso", pcb->PID);

    log_destroy(log);
    freePCB(pcb);
}

void mostrarMetricasDeEstado(t_log* logger,PCB* pcb){

    log_trace(logger, "Metricas de estado de PID: %d\n", pcb->PID);

        for (int i = 0; i < 8; i++) {
            log_trace(logger, "Veces que entro a %s: %d", nombre_estado(i), pcb->ME[i]);
            log_trace(logger, "Tiempo en %s: %" PRId64 "\n", nombre_estado(i), temporal_gettime(pcb->MT[i]));
        }

}