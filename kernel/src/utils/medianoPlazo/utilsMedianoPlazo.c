#include "medianoPlazo.h"

void informarMemoriaSuspension(Proceso* proceso){
    int socketMemoria = crear_conexion(IPMemoria, puertoMemoria);
    if(socketMemoria == -1) {
        log_error(logger, "No se pudo conectar a memoria para informar suspensión del proceso %d", proceso->PID);
        return;
    }
    //si establecio conexion, le informo

    //TODO: enviar mensaje a memoria

}