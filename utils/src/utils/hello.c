#include <utils/hello.h>

t_log * logger;


void* serializar_pcb(PCB* pcb, int* bytes) {
    /*int desplazamiento = 0;
    int cant_estados = 0;

    // Contamos cuántos nodos tiene la lista de estados (ME)
    listaEstado* cursor = pcb->ME;
    while (cursor) {
        cant_estados++;
        cursor = cursor->siguiente;
    }

    // Calculamos cuántos bytes necesitamos para serializar todo
    *bytes = sizeof(int)        // PID
           + sizeof(int)        // PC (entero al que apunta)
           + sizeof(int) * 2    // MT (2 métricas de tiempo)
           + sizeof(int)        // cantidad de estados (entero)
           + cant_estados * (sizeof(int) * 2); // tipo y cantidad por cada estado

    // Reservamos un buffer para copiar todo ahí
    void* stream = malloc(*bytes);

    // Vamos copiando los datos en el stream (en orden)
    // 1. PID
    memcpy(stream + desplazamiento, &pcb->PID, sizeof(int));
    desplazamiento += sizeof(int);

    // 2. PC (el valor entero, no el puntero)
    memcpy(stream + desplazamiento, pcb->PC, sizeof(int));
    desplazamiento += sizeof(int);

    // 3. MT
    memcpy(stream + desplazamiento, pcb->MT, sizeof(int) * 2);
    desplazamiento += sizeof(int) * 2;

    // 4. Cantidad de nodos de la lista ME
    memcpy(stream + desplazamiento, &cant_estados, sizeof(int));
    desplazamiento += sizeof(int);

    // 5. Serializamos cada nodo: tipo de estado y su cantidad
    cursor = pcb->ME;
    while (cursor) {
        memcpy(stream + desplazamiento, &cursor->tipo, sizeof(int));
        desplazamiento += sizeof(int);

        memcpy(stream + desplazamiento, &cursor->cantidad, sizeof(int));
        desplazamiento += sizeof(int);

        cursor = cursor->siguiente;
    }

    // Retornamos el buffer ya serializado
    return stream;*/
	return NULL;
}

PCB* deserializar_pcb(void* stream) {
    /*int desplazamiento = 0;

    // Reservamos memoria para el PCB
    PCB* pcb = malloc(sizeof(PCB));
    pcb->PC = malloc(sizeof(int)); // También reservamos para el PC

    // 1. Leemos PID
    memcpy(&pcb->PID, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    // 2. Leemos PC (el valor entero)
    memcpy(pcb->PC, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    // 3. Leemos MT (dos enteros)
    memcpy(pcb->MT, stream + desplazamiento, sizeof(int) * 2);
    desplazamiento += sizeof(int) * 2;

    // 4. Leemos la cantidad de nodos de la lista de estados (ME)
    int cant_estados = 0;
    memcpy(&cant_estados, stream + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    // 5. Reconstruimos la lista ME nodo por nodo
    listaEstado* primero = NULL;
    listaEstado* ultimo = NULL;

    for (int i = 0; i < cant_estados; i++) {
        // Creamos un nuevo nodo
        listaEstado* nuevo = malloc(sizeof(listaEstado));

        // Leemos el tipo de estado
        memcpy(&nuevo->tipo, stream + desplazamiento, sizeof(int));
        desplazamiento += sizeof(int);

        // Leemos la cantidad
        memcpy(&nuevo->cantidad, stream + desplazamiento, sizeof(int));
        desplazamiento += sizeof(int);

        nuevo->siguiente = NULL; // Inicializamos el puntero al siguiente

        // Lo agregamos a la lista
        if (primero == NULL) {
            primero = nuevo;
            ultimo = nuevo;
        } else {
            ultimo->siguiente = nuevo;
            ultimo = nuevo;
        }
    }

    // Asignamos la lista ya armada al PCB
    pcb->ME = primero;

    return pcb;*/
	return NULL;
}

// void destruir_lista_estado(listaEstado* lista) {
//     listaEstado* actual = lista;
//     while (actual != NULL) {
//         listaEstado* siguiente = actual->siguiente;
//         free(actual);
//         actual = siguiente;
//     }
// }

void destruir_pcb(PCB* pcb) {
    if (pcb == NULL) return;

    // if (pcb->PC != NULL) {
    //     free(pcb->PC);
    // }

    // if (pcb->ME != NULL) {
    //     destruir_lista_estado(pcb->ME);
    // }

    free(pcb);
}
///====================================================================================PCB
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
	printf("conecto");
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

int iniciar_servidor(char* puerto,t_log*logger){

	int socket_servidor;

	struct addrinfo hints, *servinfo, *p;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(NULL, puerto, &hints, &servinfo);

	// Creamos el socket de escucha del servidor
		socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);

	// Asociamos el socket a un puerto
		bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);

	// Escuchamos las conexiones entrantes
		listen(socket_servidor, SOMAXCONN);

	freeaddrinfo(servinfo);
	log_info(logger, "Listo para escuchar a mi cliente"); //? Iniciacion de servidor exitosa

	return socket_servidor;
}

int esperar_cliente(int socket_servidor,t_log*logger)
{

	// Aceptamos un nuevo cliente
		int socket_cliente = accept(socket_servidor, NULL, NULL);

	log_info(logger, "Se conecto un cliente!"); //? Conexion con cliente exitosa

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
	t_log* nuevo_logger = log_create(nombreArchivo, nombreLogger, 1, LOG_LEVEL_INFO);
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
    datos_atender_cliente cliente = *(datos_atender_cliente*) arg;
    t_log* log = cliente.logger;
    int cliente_fd = cliente.cliente_fd;
	char* version = cliente.version;
    free(arg);;

    //t_list* lista;

    log_info(logger, "Atendiendo cliente en hilo: %d", cliente_fd);

	handshake* saludo = recibirHandshake(cliente_fd,version);
    if(saludo==NULL){
		log_info(log, "Algo malio sal, revise el mensaje de error en el cliente"); //!Error en lo que pide
	}
	log_info(log, "%s\n",saludo->identificador);
    log_info(log, "%s\n",saludo->conexionType);

    // while (1) {
    //     int cod_op = recibir_operacion(cliente_fd);

    //     switch (cod_op) {
    //         case MENSAJE:
    //             recibir_mensaje(cliente_fd);
    //             break;

    //         case PAQUETE:
    //             lista = recibir_paquete(cliente_fd);
    //             log_info(logger, "Me llegaron los siguientes valores:");
    //             list_iterate(lista, (void*) iterator);
    //             break;

    //         case -1:
    //             log_error(logger, "El cliente (FD: %d) se desconectó. Cerrando hilo.", cliente_fd);
    //             close(cliente_fd);
    //             return NULL;

    //         default:
    //             log_warning(logger, "Operación desconocida. No quieras meter la pata.");
    //             break;
    //     }
    // }

    return NULL;
}

void iterator(char* value) {
    log_info(logger, "%s", value);
}

int mandarHandshake(char* identificador,char* connexionType, char* version,int fd_conexion){

	int confirmacion;

	handshake* saludo = malloc(sizeof(handshake));
	strncpy(saludo->identificador, identificador, sizeof(saludo->identificador) - 1);
    strncpy(saludo->conexionType, connexionType, sizeof(saludo->conexionType) - 1);
    strncpy(saludo->version, version, sizeof(saludo->version) - 1); 
	saludo->timestamp=0; //?Se usa para test

	size_t size = sizeof(char[20]) * 4 + sizeof(long); //Tamaño de cada cosa de la struct y el header
	uint8_t* buffer = malloc(size);
	size_t offset = 0;
	char header[20] = "handshake";

	memcpy(buffer + offset, header, sizeof(char[20])); offset += sizeof(char[20]);
	memcpy(buffer + offset, &saludo->identificador, sizeof(char[20]));  offset += sizeof(char[20]);
	memcpy(buffer + offset, &saludo->conexionType, sizeof(char[20]));  offset += sizeof(char[20]);
	memcpy(buffer + offset, &saludo->version, sizeof(char[20]));  offset += sizeof(char[20]);
	memcpy(buffer + offset, &saludo->timestamp, sizeof(long));  offset += sizeof(long);

	send(fd_conexion, buffer, size, 0);
	recv(fd_conexion, &confirmacion, sizeof(int), MSG_WAITALL);

	free(saludo);
	free(buffer);

	return(confirmacion);
}

 handshake* recibirHandshake(int fd_conexion, char* version){;

	size_t size = sizeof(char[20]) * 4 + sizeof(long); //Tamaño de cada cosa de la struct y el header
	uint8_t* buffer = malloc(size);
	size_t offset = 0;

	recv(fd_conexion, buffer, (sizeof(char[20])*4+sizeof(long)), MSG_WAITALL);

	char headerEsperado[20] = "handshake";
	char header[20];
	memcpy(header, buffer + offset, sizeof(char[20]));
	offset += sizeof(char[20]);	

	if(strncmp(header, headerEsperado, sizeof(header)) == 0){

		handshake* saludo = malloc(sizeof(handshake));

		memcpy(saludo->identificador, buffer + offset, sizeof(char[20]));
		offset += sizeof(char[20]);

		memcpy(saludo->conexionType, buffer + offset, sizeof(char[20]));
		offset += sizeof(char[20]);

		memcpy(saludo->version, buffer + offset, sizeof(char[20]));
		offset += sizeof(char[20]);

		memcpy(&saludo->timestamp, buffer + offset, sizeof(long));
		offset += sizeof(long);

		if(strcmp(saludo->version, version) == 0){
			int valor = 1;
			send(fd_conexion, &valor, sizeof(int), 0); //* Todo joya
			return saludo;
		}
		else{
			int valor = -1;
			send(fd_conexion, &valor, sizeof(int), 0); //!No se esta en la misma version, ERROR:-1
			return NULL;
		}
	}

	else{
		int valor = 0;
		send(fd_conexion, &valor, sizeof(int), 0); //!No se mando handshake, ERROR:0
		return NULL;
	}
 }