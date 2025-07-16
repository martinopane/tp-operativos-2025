
#include "main.h"

t_dictionary* tablaProcesos;
bool* paginas_ocupadas;
char* memoria;
int tam_memoria;
int tam_pagina;
int cant_paginas;
int ENTRADAS_POR_TABLA;
int cantidad_niveles;
char* path_base;
t_log* loggerMemoria;
t_dictionary* offsetSwap; 

int main(int argc, char *argv[]) {

    char* configNombre = "memoria.config";//argv[1];
    loggerMemoria = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_TRACE);


    t_config* configMemoria = iniciar_config(configNombre);
    char* puerto_escucha = config_get_string_value(configMemoria, "PUERTO_ESCUCHA");
    int server_fd = iniciar_servidor(puerto_escucha, loggerMemoria);

    tablaProcesos = dictionary_create();
    offsetSwap = dictionary_create();


    cantidad_niveles = config_get_int_value(configMemoria, "CANTIDAD_NIVELES");
    ENTRADAS_POR_TABLA = config_get_int_value(configMemoria, "ENTRADAS_POR_TABLA");
    tam_memoria = config_get_int_value(configMemoria, "TAM_MEMORIA");
    tam_pagina = config_get_int_value(configMemoria, "TAM_PAGINA");

    cant_paginas = tam_memoria / tam_pagina;
    memoria = malloc(tam_memoria);
    memset(memoria, 0, tam_memoria);
    paginas_ocupadas = calloc(cant_paginas, sizeof(bool)); 
    printf("Tamaño de paginas_ocupadas: %d\n", cant_paginas);
    path_base = config_get_string_value(configMemoria, "PATH_DUMP");


    pthread_t hilo_escucha;
    datos_escucha_servidor*datos = malloc(sizeof(datos_escucha_servidor));
    datos->server_fd = server_fd;
    datos->version = strdup(ver);
    datos->tipo_modulo = strdup("GENERAL");
    pthread_create(&hilo_escucha, NULL, aceptar_conexiones_wrapper, datos);
    pthread_join(hilo_escucha, NULL);
    
    free(memoria);
    config_destroy(configMemoria);
    log_destroy(loggerMemoria);  // ✅ Recién después de que terminan todos los hilos

    return EXIT_SUCCESS;
}