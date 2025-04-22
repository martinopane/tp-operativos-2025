#include <utils/hello.h>
#define ver "v1.0"

int main(void) {
   
    logger = log_create("memoria.log", "logger", 1, LOG_LEVEL_DEBUG);//!Para que no llore el paquete
    
    t_config* configMemoria;
    configMemoria = iniciar_config("memoria.config");
    t_log* loggerMemoria;
   	loggerMemoria = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);
    
    //Crear el servidor
        char * PUERTO = config_get_string_value(configMemoria,"PUERTO_ESCUCHA");
        int memoria_fd = iniciar_servidor(PUERTO, loggerMemoria);
        log_info(loggerMemoria, "Memoria lista para recibir a los clientes");
    
    //Esperar y atender los clientes que van llegando
        while (1) {
            int cliente_fd = esperar_cliente(memoria_fd, loggerMemoria); 

            if (cliente_fd == -1) {
                continue; 
            }

            datos_atender_cliente* cliente = malloc(sizeof(datos_atender_cliente));
            cliente->cliente_fd = cliente_fd;
            cliente->logger = loggerMemoria;
            cliente->version = ver;

            pthread_t thread; //!Hablarlo, y lo del log de hello
            pthread_create(&thread, NULL, atender_cliente, cliente);
            pthread_detach(thread);
        }
		
	return EXIT_SUCCESS;
}




