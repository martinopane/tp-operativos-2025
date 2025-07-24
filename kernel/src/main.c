#include "main.h"

int main(int argc, char *argv[]){

    //*Datos
        long tamanioPseudocodigo = strtol(argv[2], NULL, 10);
        char* configNombre = argv[3];
        char* pseudocodigo = argv[1]; 
        const char* prefijo = "src/revenge-of-the-cth-pruebas/";
        char* path_original = strdup(pseudocodigo);  // Copia segura
        asprintf(&pseudocodigo, "%s%s", prefijo, path_original);
        free(path_original);

    //TODO obtener parametros del config
        t_config *configKernel = config_create(configNombre);
        t_config *configConexiones = config_create("kernel.config");
        IPMemoria = config_get_string_value(configConexiones,"IP_MEMORIA");
        puertoMemoria = config_get_string_value(configConexiones,"PUERTO_MEMORIA");
        protocoloNew = config_get_string_value(configKernel,"ALGORITMO_INGRESO_A_READY");
        protocoloReady = config_get_string_value(configKernel,"ALGORITMO_CORTO_PLAZO");
        puertoDispatch = config_get_string_value(configConexiones,"PUERTO_ESCUCHA_DISPATCH");
        puertoInterrupt = config_get_string_value(configConexiones,"PUERTO_ESCUCHA_INTERRUPT");
        puertoIO = config_get_string_value(configConexiones,"PUERTO_ESCUCHA_IO");
        TIEMPOSLEEP = config_get_int_value(configKernel,"TIEMPO_SUSPENSION");
        logLevel = log_level_from_string(config_get_string_value(configConexiones,"LOG_LEVEL"));

    //**inicializar TODAS las cosas
        //Iniciar las colas
            colaNew=getColaNew();
            colaExit=getColaExit();
            colaReady=getColaReady();
            colaSuspReady = queue_create();
            dispositivoIO = dictionary_create();

        //Iniciar los semaforos
            sem_init(&semaforoColaNew, 0, 0);
            sem_init(&semaforoColaReady, 0, 0);
            sem_init(&semaforoColaExit, 0, 0);
            sem_init(&semaforoSeLiberoMemoria, 0, 1);
            sem_init(&semaforoSuspReady, 0, 0);
            sem_init(&esperandoLargoPlazo, 0, 0);

        //Iniciar los mutex
            sem_init(&mutexReady, 0, 1);
            sem_init(&mutexNew, 0, 1);
            sem_init(&mutexExit, 0, 1);
            sem_init(&mutexSuspReady, 0, 1);
            sem_init(&mutexInterrupt, 0, 1);


        if(strcmp(protocoloNew, "PMCP") == 0){
            colaRecienIngresados = getColaNew();
            sem_init(&semaforoColaRecienIngresados, 0, 0);
            sem_init(&mutexRecienIngresados, 0, 1);
        }
        

    //** hacer largo plazo entrada
        pthread_t hiloIO;
        pthread_create(&hiloIO,NULL,funcion_servidorIO,NULL);
    
    //** hacer largo plazo entrada
        pthread_t hiloLargoPlazo;
        pthread_create(&hiloLargoPlazo,NULL,planificacionLargoPlazoMemoria,NULL);

    //** hacer corto plazo
        pthread_t hiloCortoPlazo;
        pthread_create(&hiloCortoPlazo,NULL,funcion_servidorCPU,NULL);

    //** hacer largo plazo EXIT
        pthread_t hiloLargoPlazoExit;
        pthread_create(&hiloLargoPlazoExit,NULL,planificacionLargoPlazoLiberar,NULL);

    //**LEE HASTA QUE SE INGRSE UN ENTER
        char* leido;	
        leido = readline(">");
        while (strcmp(leido,""))
        {	
            leido = readline(">");
        }

    //** meter el path del psudocogigo en new
        Proceso* proceso = malloc(sizeof(Proceso));
        proceso->PID = contadorPID;
        contadorPID++;
        proceso->path = pseudocodigo;
        proceso->tamanio = tamanioPseudocodigo;
        creacionDeProceso(*proceso);
        colaNewEnqueue(colaNew,proceso);
        sem_post(&semaforoColaNew);
        sem_post(&esperandoLargoPlazo);

        if(strcmp(protocoloReady, "SRT") == 0){
            sem_init(&esperaInterrupt, 0, 0);
            pthread_t hiloDeInterrupt;
            pthread_create(&hiloDeInterrupt,NULL,hiloInterrupt,NULL);
        }

    //** agregar join de todos los hilos
        pthread_join(hiloLargoPlazo,NULL);
        pthread_join(hiloLargoPlazoExit,NULL);
        pthread_join(hiloCortoPlazo,NULL);

    return 0;
}

/*int testIO(){

    puertoIO = "38962";
    dispositivoIO = dictionary_create();

    pthread_t hiloDeIO;
    pthread_create(&hiloDeIO,NULL,funcion_servidorIO,NULL);

    char* leido;	
        leido = readline(">");
        while (strcmp(leido,""))
        {	
            leido = readline(">");
        }

    nodoIO* nodo = dictionary_get(dispositivoIO,"DISCO");

    t_info_IO info;
    info.tiempo_uso_IO = 10;
    Proceso* p = malloc(sizeof(Proceso));
    info.pcb = inicializarPCB(1, p);

    queue_push(nodo->peticiones, &info);
    sem_post(&nodo->semaforoPeticiones);

        while(1){}
}*/

/*int main(void) {

    logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG); //!es para que el paquete no se rompa

    t_log* loggerKernel;
    loggerKernel = iniciar_logger("kernel.log", "KL_LOG");
        t_config* configKernel;
    configKernel = iniciar_config("kernel.config"); //! Le cambie la direccion para mi maquina
	
    //Hilo para que kernel sea cliente de memoria
        pthread_t threadMemoria;
        pthread_create(&threadMemoria, NULL, conectar_kernel_memoria, configKernel);
    
	void iterator(char* value);

    //Creo el hilo de conexion con IO
        char* puertoIO = config_get_string_value(configKernel,"PUERTO_ESCUCHA_IO");
        hilo_servidor* kernelIO = inicializar_hilo_servidor(puertoIO, loggerKernel);
        pthread_t threadIO;
        pthread_create(&threadIO, NULL, funcion_servidor, kernelIO);

    //Creo el hilo de conexion con CPU DISPATCH
        char* puertoCPUDispatch = config_get_string_value(configKernel,"PUERTO_ESCUCHA_DISPATCH");
        hilo_servidor* kernelCPUDispatch = inicializar_hilo_servidor(puertoCPUDispatch, loggerKernel);
        pthread_t threadCPUDispatch;
        pthread_create(&threadCPUDispatch, NULL, funcion_servidor, kernelCPUDispatch);

    //Creo el hilo de conexion con CPU INTERRUPT
        char* puertoCPUInterrupt = config_get_string_value(configKernel,"PUERTO_ESCUCHA_INTERRUPT");
        hilo_servidor* kernelCPUInterrupt = inicializar_hilo_servidor(puertoCPUInterrupt, loggerKernel);
        pthread_t threadCPUInterrupt;
        pthread_create(&threadCPUInterrupt, NULL, funcion_servidor, kernelCPUInterrupt);

    //Espero a que terminen los hilos
        pthread_join(threadIO, NULL);
        pthread_join(threadCPUDispatch, NULL);
        pthread_join(threadCPUInterrupt, NULL);

}*/

