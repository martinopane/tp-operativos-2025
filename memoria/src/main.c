#include <utils/hello.h>


int main(void) {
   
    
	logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);
    
	void iterator(char* value);
    
	int memoria_fd = iniciar_servidor();
    
	log_info(logger, "Memoria lista para recibir al Kernel");
    
	 while (1) {
        int cliente_fd = esperar_cliente(memoria_fd); 

        if (cliente_fd == -1) {
            continue; 
        }

        int* fd_cliente_ptr = malloc(sizeof(int));
        *fd_cliente_ptr = cliente_fd;

        pthread_t thread;
        pthread_create(&thread, NULL, atender_cliente, fd_cliente_ptr);
        pthread_detach(thread);
    }
		
	return EXIT_SUCCESS;
}




