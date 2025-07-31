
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
char* log_level;

int main(int argc, char *argv[]) {

    char* configNombre = argv[1];
    loggerMemoria = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_TRACE);
    
    t_config* configMemoria = iniciar_config(configNombre);
    t_config* configDatos = iniciar_config("memoria.config");
    char* puerto_escucha = config_get_string_value(configDatos, "PUERTO_ESCUCHA");
    int server_fd = iniciar_servidor(puerto_escucha, loggerMemoria);

    tablaProcesos = dictionary_create();
    offsetSwap = dictionary_create();


    log_level = config_get_string_value(configDatos, "LOG_LEVEL");
    cantidad_niveles = config_get_int_value(configMemoria, "CANTIDAD_NIVELES");
    ENTRADAS_POR_TABLA = config_get_int_value(configMemoria, "ENTRADAS_POR_TABLA");
    tam_memoria = config_get_int_value(configMemoria, "TAM_MEMORIA");
    tam_pagina = config_get_int_value(configMemoria, "TAM_PAGINA");

    cant_paginas = tam_memoria / tam_pagina;
    memoria = malloc(tam_memoria);
    memset(memoria, 0, tam_memoria);
    paginas_ocupadas = calloc(cant_paginas, sizeof(bool)); 
    path_base = config_get_string_value(configDatos, "DUMP_PATH");
    printf("dump_path es: %s", path_base);


    pthread_t hilo_escucha;
    datos_escucha_servidor*datos = malloc(sizeof(datos_escucha_servidor));
    datos->server_fd = server_fd;
    datos->version = strdup(ver);
    datos->tipo_modulo = strdup("GENERAL");
    pthread_create(&hilo_escucha, NULL, aceptar_conexiones_wrapper, datos);
    pthread_join(hilo_escucha, NULL);
    
    free(memoria);
    config_destroy(configMemoria);
    config_destroy(configDatos);
    log_destroy(loggerMemoria);  // ✅ Recién después de que terminan todos los hilos

    return EXIT_SUCCESS;
}