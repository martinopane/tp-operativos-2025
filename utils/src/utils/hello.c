#include <utils/hello.h>
//! #define PUERTO "38960"
t_log * logger;

int crear_conexion(char *ip, char* puerto)
{
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(ip, puerto, &hints, &server_info);

	// Ahora vamos a crear el socket.
	// int socket_cliente = 0;
		int socket_cliente = socket(server_info->ai_family,
							server_info->ai_socktype,
							server_info->ai_protocol);

	// Ahora que tenemos el socket, vamos a conectarlo
		connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);

	freeaddrinfo(server_info);

	return socket_cliente;
}

void* serializar_paquete(t_paquete* paquete, int bytes)
{
	void * magic = malloc(bytes);
	int desplazamiento = 0;

	memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento+= paquete->buffer->size;

	return magic;
}

void enviar_mensaje(char* mensaje, int socket_cliente)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = MENSAJE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2*sizeof(int);

	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
	eliminar_paquete(paquete);
}

void crear_buffer(t_paquete* paquete)
{
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}

t_paquete* crear_paquete(void)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = PAQUETE;
	crear_buffer(paquete);
	return paquete;
}

void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(int);
}

void enviar_paquete(t_paquete* paquete, int socket_cliente)
{
	int bytes = paquete->buffer->size + 2*sizeof(int);
	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
}

void eliminar_paquete(t_paquete* paquete)
{
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}

void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}

t_log* logger;

int iniciar_servidor(const char *PUERTO, t_log* log)
{

	int socket_servidor;

	struct addrinfo hints, *servinfo, *p;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(NULL, PUERTO, &hints, &servinfo);

	// Creamos el socket de escucha del servidor
		socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);

	// Asociamos el socket a un puerto
		bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);

	// Escuchamos las conexiones entrantes
		listen(socket_servidor, SOMAXCONN);

	freeaddrinfo(servinfo);
	log_trace(log, "Listo para escuchar a mi cliente"); //? Iniciacion de servidor exitosa

	return socket_servidor;
}

int esperar_cliente(int socket_servidor, t_log* log)
{

	// Aceptamos un nuevo cliente
		int socket_cliente = accept(socket_servidor, NULL, NULL);

	log_info(log, "Se conecto un cliente!"); //? Conexion con cliente exitosa

	return socket_cliente;
}

int recibir_operacion(int socket_cliente)
{
	int cod_op;
	if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		close(socket_cliente);
		return -1;
	}
}

void* recibir_buffer(int* size, int socket_cliente)
{
	void * buffer;

	recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
	buffer = malloc(*size);
	recv(socket_cliente, buffer, *size, MSG_WAITALL);

	return buffer;
}

void recibir_mensaje(int socket_cliente)
{
	int size;
	char* buffer = recibir_buffer(&size, socket_cliente);
	log_info(logger, "Me llego el mensaje %s", buffer);
	free(buffer);
}

t_list* recibir_paquete(int socket_cliente)
{
	int size;
	int desplazamiento = 0;
	void * buffer;
	t_list* valores = list_create();
	int tamanio;

	buffer = recibir_buffer(&size, socket_cliente);
	while(desplazamiento < size)
	{
		memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
		desplazamiento+=sizeof(int);
		char* valor = malloc(tamanio);
		memcpy(valor, buffer+desplazamiento, tamanio);
		desplazamiento+=tamanio;
		list_add(valores, valor);
	}
	free(buffer);
	return valores;
}

void paquete(int conexion)
{
    // Ahora toca lo divertido!
    char* leido = NULL;
    t_paquete* paquete = crear_paquete();


    // Leemos y esta vez agregamos las lineas al paquete
    leido = readline("> ");
    while(strcmp(leido, "") != 0){
        agregar_a_paquete(paquete, leido, strlen(leido) + 1);
        free(leido);
        leido = readline("> ");
    }

    // ¡No te olvides de liberar las líneas y el paquete antes de regresar!
    free(leido);

    //ENVIAR PAQUETE
    enviar_paquete(paquete, conexion);

    //ELIMINAR PAQUETE
    eliminar_paquete(paquete);

}

t_log* iniciar_logger(char* nombreArchivo, char* nombreLogger)
{
	t_log* nuevo_logger = log_create(nombreArchivo, nombreLogger, 1, LOG_LEVEL_TRACE);
	if (nuevo_logger == NULL)
	{
		perror("Algo raro paso con el Log.");
		exit(EXIT_FAILURE);
	}
	
	return nuevo_logger;
}



void terminar_programa(int conexion, t_log* logger, t_config* config)
{

    log_destroy(logger);
	config_destroy(config);
	liberar_conexion(conexion);
}

t_config* iniciar_config(char* direccionArchivo)
{
	t_config* nuevo_config = config_create(direccionArchivo);
	if (nuevo_config == NULL)
	{
		perror("Algo raro paso con la config.");
		exit(EXIT_FAILURE);
	}
	
	return nuevo_config;
}


void* atender_cliente(void* arg) {
    
	datos_atender_cliente* args = (datos_atender_cliente*) arg;
    int cliente_fd = args->cliente_fd;
    t_log* log = args->logger;
    free(arg);

    t_list* lista;

    log_info(log, "Atendiendo cliente en FD: %d", cliente_fd);

    while (1) {
        int cod_op = recibir_operacion(cliente_fd);

        switch (cod_op) {
            case MENSAJE:
                recibir_mensaje(cliente_fd);
                break;

            case PAQUETE:
                lista = recibir_paquete(cliente_fd);
                log_info(log, "Me llegaron los siguientes valores:");
                list_iterate(lista, (void*) iterator);
                break;

            case -1:
                log_error(log, "El cliente (FD: %d) se desconectó. Cerrando hilo.", cliente_fd);
                close(cliente_fd);
                return NULL;

            default:
                log_warning(log, "Operación desconocida. No quieras meter la pata.");
                break;
        }
    }

    return NULL;
}

void iterator(char* value) {
    log_info(logger, "%s", value);
}