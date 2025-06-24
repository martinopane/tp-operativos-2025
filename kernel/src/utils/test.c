#include "main.h"

int main() {
    // Creo el logger global
    logger = log_create("kernel_test.log", "testLogger", true, LOG_LEVEL_TRACE);
    if (!logger) {
        printf("Error creando logger\n");
        return 1;
    }

    // Creo un PCB de prueba
    PCB pcb;
    pcb.PID = 42;
    pcb.estadoActual = NEW;

    // Inicializo métricas de estado para mostrarMetricasDeEstado
    for (int i = 0; i < 5; i++) {
        pcb.ME[i] = malloc(sizeof(Estado));
        pcb.ME[i]->cantidadDeVecesQueEntro = i * 10 + 1;  // ejemplo
        pcb.MT[i] = i * 100; // ejemplo tiempo en ms
    }

    printf("Probando syscallRecibida\n");
    syscallRecibida(pcb, "read");

    printf("Probando creacionDeProceso\n");
    creacionDeProceso(pcb);

    printf("Probando cambioDeEstado\n");
    cambioDeEstado(pcb, READY);

    printf("Probando motivoDeBloqueo\n");
    motivoDeBloqueo(pcb, "DISCO");

    printf("Probando finDeIO\n");
    finDeIO(pcb);

    printf("Probando desalojoCPU\n");
    desalojoCPU(pcb);

    printf("Probando finDeProceso\n");
    finDeProceso(pcb);

    printf("Probando mostrarMetricasDeEstado\n");
    mostrarMetricasDeEstado(logger, pcb);

    // Limpio
    for (int i = 0; i < 5; i++) {
        free(pcb.ME[i]);
    }

    log_destroy(logger);

    printf("Test finalizado, revisá kernel_test.log\n");
    return 0;
}

/*int main(){
    //**inicializar TODAS las cosas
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

    //** hacer largo plazo entrada
        pthread_t hiloLargoPlazo;
        pthread_create(&hiloLargoPlazo,NULL,planificacionLargoPlazoMemoria,NULL);

    //** hacer largo plazo EXIT
        pthread_t hiloLargoPlazoExit;
        pthread_create(&hiloLargoPlazoExit,NULL,planificacionLargoPlazoLiberar,NULL);

    //** meter el path del psudocogigo en new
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

/*int main(){
    t_log* logger = log_create("log.log", "TEST", true, LOG_LEVEL_TRACE);
    ProcesoReady* procesoReady = malloc(sizeof(ProcesoReady));
    procesoReady->IP = "111";
    procesoReady->PUERTO = "111";
    procesoReady->tipoDeProtocoloNew = "FIFO";
    procesoReady->tipoDeProtocoloReady = "FIFO";

    PCB pcbGenerico;
    Proceso procesoGenerico;
    colaNew=getColaNew();
    colaReady=getColaReady();
    colaExit=getColaExit();
    sem_init(&semaforoColaNew, 0, 0);
    sem_init(&semaforoColaReady, 0, 0);
    sem_init(&semaforoColaExit, 0, 0);
    sem_init(&mutexReady, 0, 1);
    sem_init(&mutexNew, 0, 1);
    sem_init(&mutexExit, 0, 1);

    colaNewEnqueue(colaNew,pcbGenerico,procesoGenerico);
    sem_post(&semaforoColaNew);
    colaNewEnqueue(colaNew,pcbGenerico,procesoGenerico);
    sem_post(&semaforoColaNew);
    colaNewEnqueue(colaNew,pcbGenerico,procesoGenerico);
    sem_post(&semaforoColaNew);

    pthread_t hiloLargoPlazo;
    pthread_create(&hiloLargoPlazo,NULL,planificacionLargoPlazoMemoria,procesoReady);

    LiberarPCB* arg = malloc(sizeof(LiberarPCB));
    arg->IP = "hola";
    arg->PUERTO = "mundo";
    arg->logLevel = 0;

    pthread_t hiloLargoPlazoExit;
    pthread_create(&hiloLargoPlazoExit,NULL,planificacionLargoPlazoLiberar,arg);

    while(1){
        sem_wait(&semaforoColaReady);
        sem_wait(&mutexReady);
        PCB pcbMostrar = colaReadyDequeue(colaReady);
        sem_post(&mutexReady);
        mostrarMetricasDeEstado(logger,pcbMostrar);
    }

}*/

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