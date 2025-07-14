#include "medianoPlazo.h"

void informarMemoriaSuspension(PCB* pcb){
    int socketMemoria = crear_conexion(IPMemoria, puertoMemoria);
    if(socketMemoria == -1) {
       // log_error(logger, "No se pudo conectar a memoria para informar suspensión del proceso %d", pcb->PID);
        return;
    }
    //si establecio conexion, le informo
    mandarHandshake("KERNEL","Suspender_Proceso", ver,socketMemoria);
    send(socketMemoria, &pcb->PID, sizeof(int), 0);
    if(recv(socketMemoria, NULL, 0, 0) <= 0) {
     //   log_error(logger, "Error al enviar información de suspensión del proceso %d a memoria", pcb->PID);
    }
    
    
    liberar_conexion(socketMemoria);

    sem_post(&semaforoSeLiberoMemoria);
}