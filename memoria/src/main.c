#include <utils/hello.h>


int main(void) {
   
    
	logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);
    
	void iterator(char* value);
    
	int memoria_fd = iniciar_servidor();
    
	log_info(logger, "Memoria lista para recibir al Kernel");
    
	int kernel_fd = esperar_cliente(memoria_fd);

	//Recibir mensaje y loggearlo
		t_list* lista;
		while (1) {
			int cod_op = recibir_operacion(kernel_fd);
			switch (cod_op) {
			case MENSAJE:
				recibir_mensaje(kernel_fd);
				break;
			case PAQUETE:
				lista = recibir_paquete(kernel_fd);
				log_info(logger, "Me llegaron los siguientes valores:\n");
				list_iterate(lista, (void*) iterator);
				break;
			case -1:
				log_error(logger, "el kernel se desconecto. Terminando memoria");
				return EXIT_FAILURE;
			default:
				log_warning(logger,"Operacion desconocida. No quieras meter la pata");
				break;
			}
		}
		
	return EXIT_SUCCESS;
}

void iterator(char* value) {
	log_info(logger,"%s", value);
}


