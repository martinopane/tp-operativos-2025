#include "main.h"

void queue(ColaNew *cola, PCB nuevoPCB) {
    colaNew *nuevoNodo = (colaNew *)malloc(sizeof(colaNew));
    if (nuevoNodo == NULL) {
        perror("malloc");
        exit(1);
    }

    nuevoNodo->datoPCB = nuevoPCB;
    nuevoNodo->siguiente = NULL;

    if (cola->ultimo != NULL) {
        cola->ultimo->siguiente = nuevoNodo;
    } else {
        cola->primero = nuevoNodo;
    }

    cola->ultimo = nuevoNodo;
}

PCB dequeue(ColaNew *cola) {
    PCB vacio = {0}; // para retornar si la cola está vacía

    if (cola->primero == NULL) {
        printf("Cola vacía\n");
        return vacio;
    }

    colaNew *temp = cola->primero;
    PCB resultado = temp->datoPCB;
    cola->primero = temp->siguiente;

    if (cola->primero == NULL) {
        cola->ultimo = NULL; // la cola ahora está vacía
    }

    free(temp);
    return resultado;
}
