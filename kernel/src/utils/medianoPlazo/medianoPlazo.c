#include "medianoPlazo.h"

void* planificacionMedianoPlazo(void* arg){
    PCB *pcb=arg;
    usleep(TIEMPOSLEEP); //! definir variable global para tiempo suspension

    if((pcb!=NULL) && (pcb->estadoActual==BLOCK))
    {   
        cambioDeEstado(pcb,SUSP_BLOCKED);
        informarMemoriaSuspension(pcb);
    }
}       

