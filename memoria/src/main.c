
#include "main.h"

t_dictionary* tablaProcesos;
bool* paginas_ocupadas;
char* memoria;
int tam_memoria;
int tam_pagina;
int cant_paginas;
int ENTRADAS_POR_TABLA;
int cantidad_niveles;
t_log* loggerMemoria;
t_dictionary* offsetSwap; //Tiene de key los PID y de value el offset en archivo swap

int main(void) {
    loggerMemoria = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);


    t_config* configMemoria = iniciar_config("/home/utnso/tp-2025-1c-Mac-nnifico/memoria/memoria.config");
    char* puerto_escucha = config_get_string_value(configMemoria, "PUERTO_ESCUCHA");
    int server_fd = iniciar_servidor(puerto_escucha, loggerMemoria);

    tablaProcesos = dictionary_create();


    cantidad_niveles = config_get_int_value(configMemoria, "CANTIDAD_NIVELES");
    tam_memoria = config_get_int_value(configMemoria, "TAM_MEMORIA");
    tam_pagina = config_get_int_value(configMemoria, "TAM_PAGINA");

    cant_paginas = tam_memoria / tam_pagina;
    memoria = malloc(tam_memoria);
    paginas_ocupadas = calloc(cant_paginas, sizeof(bool)); // todas libres inicialmente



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