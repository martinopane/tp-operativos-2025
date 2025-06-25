#include "logsMinimos.h"

void syscallRecibida(PCB pcb, char* syscallName){

    t_log* log = log_create("kernel.log","loggerSyscall",1,logLevel);

    log_trace(log,"## (%d) - Solicitó syscall: %s", pcb.PID, syscallName);

    log_destroy(log);
}

void creacionDeProceso(Proceso proceso){

    t_log* log = log_create("kernel.log","loggerCrearProceso",1,logLevel);

    log_trace(log,"## (%d) Se crea el proceso - Estado: NEW", proceso.PID);

    log_destroy(log);
}

void cambioDeEstado(PCB* pcb, estado proxEstado){

    t_log* log = log_create("kernel.log","loggerCambioEstado",1,logLevel);

    log_trace(log, "## (%d) Pasa del estado %s al estado %s", pcb->PID, nombre_estado(pcb->estadoActual), nombre_estado(proxEstado));
    pcb->estadoActual = proxEstado;
    pcb->ME[proxEstado]++;

    log_destroy(log);
}

void motivoDeBloqueo(PCB pcb, char* dispositivoIO){

    t_log* log = log_create("kernel.log","loggerMotivoBLoqueo",1,logLevel);

    log_trace(log, "## (%d) - Bloqueado por IO: %s", pcb.PID, dispositivoIO);

    log_destroy(log);
}

void finDeIO(PCB pcb){

    t_log* log = log_create("kernel.log","loggerFinIO",1,logLevel);

    log_trace(log, "## (%d) finalizó IO y pasa a READY", pcb.PID);

    log_destroy(log);
}

void desalojoCPU(PCB pcb){

    t_log* log = log_create("kernel.log","loggerDesalojo",1,logLevel);

    log_trace(log, "## (%d) - Desalojado por algoritmo SJF/SRT", pcb.PID);

    log_destroy(log);
}

void finDeProceso(PCB pcb){

    t_log* log = log_create("kernel.log","loggerFinProceso",1,logLevel);

    log_trace(log, "## (%d) - Finaliza el proceso", pcb.PID);

    log_destroy(log);
}

void mostrarMetricasDeEstado(t_log* logger,PCB pcb){

    log_trace(logger, "Metricas de estado de PID: %d\n", pcb.PID);

        log_trace(logger, "Veces que entro a NEW: %d", *pcb.ME[NEW]);
        log_trace(logger, "Tiempo en NEW: %d\n", pcb.MT[NEW]);

        log_trace(logger, "Veces que entro a READY: %d", *pcb.ME[READY]);
        log_trace(logger, "Tiempo en READY: %d\n", pcb.MT[READY]);

        log_trace(logger, "Veces que entro a SUSP: %d", *pcb.ME[SUSP]);
        log_trace(logger, "Tiempo en SUSP: %d\n", pcb.MT[SUSP]);

        log_trace(logger, "Veces que entro a BLOCK: %d", *pcb.ME[BLOCK]);
        log_trace(logger, "Tiempo en BLOCK: %d\n", pcb.MT[BLOCK]);

        log_trace(logger, "Veces que entro a EXEC: %d", *pcb.ME[EXEC]);
        log_trace(logger, "Tiempo en EXEC: %d\n", pcb.MT[EXEC]);

        log_trace(logger, "Veces que entro a EXIT: %d", *pcb.ME[EXIT]);
        log_trace(logger, "Tiempo en EXIT: %d\n", pcb.MT[EXIT]);

}