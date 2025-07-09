#include <utils/hello.h>

ColaNew* getColaNew();
void ponerPrimero(ColaNew* colaNew, Proceso* proceso);
Proceso* colaNewDequeue(ColaNew*);
void colaNewEnqueue(ColaNew*,Proceso*);
void orderedInsertColaNew(ColaNew*,Proceso*);


ColaReady* getColaReady();
void colaReadyEnqueue(ColaReady*,PCB*);
PCB* colaReadyDequeue(ColaReady*);
void orderedInsertColaReady(ColaReady*, PCB*);

ColaExit* getColaExit();
void colaExitEnqueue(ColaExit*,PCB*);
PCB* colaExitDequeue(ColaExit*);

ColaBlocked* getColaBlocked();
void colaBlockedEnqueue(ColaBlocked*,PCB*);
PCB* colaBlockedDequeue(ColaBlocked*);

void aniadirLista(ListaInterrupt** listaDeInterrupt, Interrupt* interrupt);
