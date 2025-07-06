#include "main.h"

// int main() {
//     // Crear proceso original
//     Proceso original;
//     original.path = strdup("/usr/bin/ejemplo");
//     original.tamanio = 4096;
//     original.PID = 42;

//     printf("Original:\n");
//     imprimir_proceso(&original);

//     // Serializar
//     uint32_t bytes_totales;
//     void* buffer_completo = serializar_proceso(&original, &bytes_totales);

//     // Extraer path_len del principio del buffer
//     uint32_t path_len;
//     memcpy(&path_len, buffer_completo, sizeof(uint32_t));

//     // Calcular puntero al "resto" del buffer (donde empieza path)
//     void* buffer_datos = buffer_completo + sizeof(uint32_t);

//     // Deserializar
//     Proceso* copia = deserializar_proceso(buffer_datos, path_len);

//     printf("\nDeserializado:\n");
//     imprimir_proceso(copia);

//     // Liberar memoria
//     free(original.path);
//     free(buffer_completo);
//     free(copia->path);
//     free(copia);

//     return 0;
// }

void imprimir_proceso(Proceso* p) {
    printf("Proceso:\n");
    printf("  Path: %s\n", p->path);
    printf("  Tamanio: %ld\n", p->tamanio);
    printf("  PID: %d\n", p->PID);
}

/*int main(){
    //inicializar TODAS las cosas
        //Iniciar las colas
            colaNew=getColaNew();
            colaReady=getColaReady();
            colaExit=getColaExit();

        //Iniciar los semaforos
            sem_init(&semaforoColaRecienIngresados, 0, 0);
            sem_init(&semaforoColaNew, 0, 0);
            sem_init(&semaforoColaReady, 0, 0);
            sem_init(&semaforoColaExit, 0, 0);
            sem_init(&semaforoSeLiberoMemoria, 0, 0);

        //Iniciar los mutex
            sem_init(&mutexRecienIngresados, 0, 1);
            sem_init(&mutexReady, 0, 1);
            sem_init(&mutexNew, 0, 1);
            sem_init(&mutexExit, 0, 1);

    //TODO obtener parametros del config
        IPMemoria = "1";
        puertoMemoria = "1";
        protocoloNew = "FIFO";
        protocoloReady = "SRT";
        puertoDispatch = "1";
        puertoInterrupt = "1";
        logLevel = LOG_LEVEL_TRACE;

        colaRecienIngresados = getColaNew();

    // hacer largo plazo entrada
        pthread_t hiloLargoPlazo;
        pthread_create(&hiloLargoPlazo,NULL,planificacionLargoPlazoMemoria,NULL);

    // hacer largo plazo EXIT
        pthread_t hiloLargoPlazoExit;
        pthread_create(&hiloLargoPlazoExit,NULL,planificacionLargoPlazoLiberar,NULL);

    // meter el path del psudocogigo en new
        for(int j = 0; j<5; j++){
            Proceso proceso;
            colaNewEnqueue(colaNew,proceso);
            sem_post(&semaforoColaNew);
        }
        for(int j = 0; j<5; j++){
            Proceso proceso;
            colaNewEnqueue(colaRecienIngresados,proceso);
            sem_post(&semaforoColaRecienIngresados);
        }

    Interrupt* in = malloc(sizeof(Interrupt));
    in->inProcess = false;
    aniadirLista(&listaDeInterrupt,in);

    CortoPlazo* parametro = malloc(sizeof(CortoPlazo));
    parametro->datosInterrupt = in;
    parametro->socketDispatch=1;
    planificaionCortoPlazo(parametro);
}*/

int terminarTest;

int main(){
    t_log* logger = log_create("log.log", "TEST", true, LOG_LEVEL_TRACE);

    terminarTest = 6;

    protocoloNew = "FIFO";
    protocoloReady = "SJF";
    alfaRafaga = 0.5;
    rafagaEstimadaInicial = 1;

    Proceso* procesoGenerico = malloc(sizeof(Proceso));
    procesoGenerico->PID = 1;
    procesoGenerico->tamanio = 10;
    Proceso* procesoGenerico2 = malloc(sizeof(Proceso));
    procesoGenerico2->PID = 2;
    procesoGenerico2->tamanio = 12;
    Proceso* procesoGenerico3 = malloc(sizeof(Proceso));
    procesoGenerico3->PID = 3;
    procesoGenerico3->tamanio = 13;
    Proceso* procesoGenerico4 = malloc(sizeof(Proceso));
    procesoGenerico4->PID = 4;
    Proceso* procesoGenerico5 = malloc(sizeof(Proceso));
    procesoGenerico5->PID = 5;
    Proceso* procesoGenerico6 = malloc(sizeof(Proceso));
    procesoGenerico6->PID = 6;
    Proceso* procesoGenerico7 = malloc(sizeof(Proceso));
    procesoGenerico7->PID = 7;
    procesoGenerico7->tamanio = 19;
    Proceso* procesoGenerico8 = malloc(sizeof(Proceso));
    procesoGenerico8->PID = 8;
    procesoGenerico8->tamanio = 5;
    Proceso* procesoGenerico9 = malloc(sizeof(Proceso));
    procesoGenerico9->PID = 9;
    procesoGenerico9->tamanio = 17;

    PCB* pcbGenerico = inicializarPCB(0,procesoGenerico4);
    pcbGenerico->ME[SUSP]++;
    pcbGenerico->estadoActual = SUSP;
    PCB* pcbGenerico2 = inicializarPCB(0,procesoGenerico5);
    pcbGenerico2->ME[SUSP]++;
    pcbGenerico2->estadoActual = SUSP;
    PCB* pcbGenerico3 = inicializarPCB(0,procesoGenerico6);
    pcbGenerico3->ME[SUSP]++;
    pcbGenerico3->estadoActual = SUSP;

    colaNew=getColaNew();
    colaRecienIngresados=getColaNew();
    colaReady=getColaReady();
    colaExit=getColaExit();
    colaSuspReady = queue_create();
    sem_init(&semaforoColaNew, 0, 0);
    sem_init(&semaforoColaRecienIngresados, 0, 0);
    sem_init(&semaforoColaReady, 0, 0);
    sem_init(&semaforoSuspReady, 0, 0);
    sem_init(&semaforoColaExit, 0, 0);
    sem_init(&mutexReady, 0, 1);
    sem_init(&mutexSuspReady, 0, 1);
    sem_init(&mutexNew, 0, 1);
    sem_init(&mutexRecienIngresados, 0, 1);
    sem_init(&mutexExit, 0, 1);

    colaNewEnqueue(colaNew,procesoGenerico);
    sem_post(&semaforoColaNew);
    colaNewEnqueue(colaNew,procesoGenerico2);
    sem_post(&semaforoColaNew);
    colaNewEnqueue(colaNew,procesoGenerico3);
    sem_post(&semaforoColaNew);

    colaNewEnqueue(colaRecienIngresados,procesoGenerico7);
    sem_post(&semaforoColaRecienIngresados);
    colaNewEnqueue(colaRecienIngresados,procesoGenerico8);
    sem_post(&semaforoColaRecienIngresados);
    colaNewEnqueue(colaRecienIngresados,procesoGenerico9);
    sem_post(&semaforoColaRecienIngresados);

    queue_push(colaSuspReady, pcbGenerico);
    sem_post(&semaforoSuspReady);
    queue_push(colaSuspReady, pcbGenerico2);
    sem_post(&semaforoSuspReady);
    queue_push(colaSuspReady, pcbGenerico3);
    sem_post(&semaforoSuspReady);

    pthread_t hiloLargoPlazo;
    pthread_create(&hiloLargoPlazo,NULL,planificacionLargoPlazoMemoria,NULL);

    // LiberarPCB* arg = malloc(sizeof(LiberarPCB));
    // arg->IP = "hola";
    // arg->PUERTO = "mundo";
    // arg->logLevel = 0;

    CortoPlazo* arg = malloc(sizeof(CortoPlazo));
    arg->socketDispatch=1;
    arg->datosInterrupt = malloc(sizeof(Interrupt));

    pthread_t hiloCortoPlazo;
    pthread_create(&hiloCortoPlazo,NULL,planificaionCortoPlazo,arg);

    pthread_t hiloLargoPlazoExit;
    pthread_create(&hiloLargoPlazoExit,NULL,planificacionLargoPlazoLiberar,NULL);

    // while(1){
    //     sem_wait(&semaforoColaReady);
    //     sem_wait(&mutexReady);
    //     PCB pcbMostrar = colaReadyDequeue(colaReady);
    //     sem_post(&mutexReady);
    //     log_trace(logger, "PID: %d", pcbMostrar.PID);
    // }

    while(terminarTest){}
    log_destroy(logger);
    

}

/*int main() {
    t_log* logger = log_create("log.log", "TEST", true, LOG_LEVEL_TRACE);

    PCB pcb;
    pcb.PID = 777;
    pcb.PC = 15;
    for (int i = 0; i < 5; i++) {
        pcb.ME[i] = malloc(sizeof(Estado));
        pcb.ME[i]->tipo = i;
        pcb.ME[i]->cantidadDeVecesQueEntro = i + 1;  // 1, 2, 3, 4
        pcb.MT[i] = (i + 1) * 10;  // 10, 20, 30, 40
    }
    pcb.estadoActual = EXEC;

    PCB pcb1;
    pcb1.PID = 888;
    pcb1.PC = 10;
    for (int i = 0; i < 5; i++) {
        pcb1.ME[i] = malloc(sizeof(Estado));
        pcb1.ME[i]->tipo = i;
        pcb1.ME[i]->cantidadDeVecesQueEntro = i + 2;  // 2, 3, 4, 5
        pcb1.MT[i] = (i + 2) * 10;  // 20, 30, 40, 50
    }
    pcb1.estadoActual = EXEC;

    PCB pcb2;
    pcb2.PID = 000;
    pcb2.PC = 1;
    for (int i = 0; i < 5; i++) {
        pcb2.ME[i] = malloc(sizeof(Estado));
        pcb2.ME[i]->tipo = i;
        pcb2.ME[i]->cantidadDeVecesQueEntro = i + 3;  // 3, 4, 5, 6
        pcb2.MT[i] = (i + 3) * 10;  // 30, 40, 50, 60
    }
    pcb2.estadoActual = EXEC;

    colaExit=getColaExit();
    sem_init(&semaforoColaExit, 0, 0);

    colaExitEnqueue(colaExit,pcb);
    colaExitEnqueue(colaExit,pcb1);
    colaExitEnqueue(colaExit,pcb2);
    sem_post(&semaforoColaExit);
    sem_post(&semaforoColaExit);
    sem_post(&semaforoColaExit);
    sem_init(&mutexReady, 0, 1);
    sem_init(&mutexNew, 0, 1);
    sem_init(&mutexExit, 0, 1);

    LiberarPCB* arg = malloc(sizeof(LiberarPCB));
    arg->IP = "hola";
    arg->PUERTO = "mundo";
    arg->logLevel = 0;
    planificacionLargoPlazoLiberar(arg);

    int val;
    sem_getvalue(&semaforoSeLiberoMemoria, &val);
    printf("Valor del semáforo: %d\n", val);
    return 0;
}*/