#include <utils/hello.h>

t_log * logger;


// void* serializar_pcb(PCB* pcb, int* bytes) {
//     int desplazamiento = 0;
    
//     // Calculamos los bytes necesarios
//     *bytes = sizeof(int)                  // PID
//            + sizeof(int)                  // PC
//            + sizeof(int) * 5              // MT
//            + 5 * (sizeof(int) + sizeof(int)) // Cada Estado tiene un tipo y un contador
// 		   + sizeof(estado);

//     void* stream = malloc(*bytes);

//     // 1. PID
//     memcpy(stream + desplazamiento, &pcb->PID, sizeof(int));
//     desplazamiento += sizeof(int);

//     // 2. PC
//     memcpy(stream + desplazamiento, &pcb->PC, sizeof(int));
//     desplazamiento += sizeof(int);

//     // 3. MT
//     memcpy(stream + desplazamiento, pcb->MT, sizeof(int) * 5);
//     desplazamiento += sizeof(int) * 5;

//     // 4. ME: serializamos cada Estado (tipo y cantidad)
//     for (int i = 0; i < 5; i++) {
//         int tipo = pcb->ME[i] ? pcb->ME[i]->tipo : -1; // -1 si está vacío
//         int cantidad = pcb->ME[i] ? pcb->ME[i]->cantidadDeVecesQueEntro : 0;

//         memcpy(stream + desplazamiento, &tipo, sizeof(int));
//         desplazamiento += sizeof(int);

//         memcpy(stream + desplazamiento, &cantidad, sizeof(int));
//         desplazamiento += sizeof(int);
//     }

// 	// 5. estadoActual
// 	memcpy(stream + desplazamiento, &pcb->estadoActual, sizeof(estado));
//     desplazamiento += sizeof(estado);

//     return stream;
// }

// PCB* deserializar_pcb(void* stream) {
//     int desplazamiento = 0;
//     PCB* pcb = malloc(sizeof(PCB));

//     // 1. PID
//     memcpy(&pcb->PID, stream + desplazamiento, sizeof(int));
//     desplazamiento += sizeof(int);

//     // 2. PC
//     memcpy(&pcb->PC, stream + desplazamiento, sizeof(int));
//     desplazamiento += sizeof(int);

//     // 3. MT
//     memcpy(pcb->MT, stream + desplazamiento, sizeof(int) * 5);
//     desplazamiento += sizeof(int) * 5;

//     // 4. ME
//     for (int i = 0; i < 5; i++) {
//         int tipo;
//         int cantidad;

//         memcpy(&tipo, stream + desplazamiento, sizeof(int));
//         desplazamiento += sizeof(int);

//         memcpy(&cantidad, stream + desplazamiento, sizeof(int));
//         desplazamiento += sizeof(int);

//         if (tipo != -1) {
//             pcb->ME[i] = malloc(sizeof(Estado));
//             pcb->ME[i]->tipo = tipo;
//             pcb->ME[i]->cantidadDeVecesQueEntro = cantidad;
//         } else {
//             pcb->ME[i] = NULL;
//         }
//     }

// 	// 5. estadoActual
// 	memcpy(&pcb->estadoActual, stream + desplazamiento, sizeof(estado));
//     desplazamiento += sizeof(estado);

//     return pcb;
// }

// void destruir_lista_estado(listaEstado* lista) {
//     listaEstado* actual = lista;
//     while (actual != NULL) {
//         listaEstado* siguiente = actual->siguiente;
//         free(actual);
//         actual = siguiente;
//     }
// }

void destruir_pcb(PCB* pcb) {
//     if (pcb == NULL) return;

//     for (int i = 0; i < 5; i++) {
//         if (pcb->ME[i] != NULL) {
//             free(pcb->ME[i]);
//         }
//     }

//     free(pcb);
}

const char* nombre_estado(estado est) {
    switch (est) {
        case NEW:           return "NEW";
        case READY:         return "READY";
        case SUSP:          return "SUSP";
        case BLOCK:         return "BLOCK";
        case EXEC:          return "EXEC";
        case EXIT:          return "EXIT";
        case SUSP_READY:    return "SUSP_READY";
        case SUSP_BLOCKED:  return "SUSP_BLOCKED";
        default:            return "DESCONOCIDO";
    }
}

///====================================================================================PCB
void destruir_proceso(Proceso* proceso) {
    if (proceso == NULL) return;

    if (proceso->path != NULL)
        free(proceso->path);

    free(proceso);
}

void recivir_proceso(int socket, Proceso* proceso){
	uint32_t largoPath;
    recv(socket,&largoPath,sizeof(uint32_t),0);
    void* buffer = malloc(largoPath + sizeof(int) + sizeof(long));
    int bytesrecibidos = recv(socket,buffer,largoPath + sizeof(int) + sizeof(long),0);
	printf("bytes recibidos: %d\n" , bytesrecibidos);
    proceso = deserializar_proceso(buffer, largoPath);
	free(buffer);
}

void* serializar_proceso(Proceso* p, uint32_t* bytes) {
    uint32_t path_len = strlen(p->path) + 1;  // incluye '\0'
	printf("el path_len en serializar es: %d\n", path_len);    
	*bytes = sizeof(uint32_t) + path_len + sizeof(long) + sizeof(int);
	
    void* buffer = malloc(*bytes);
    int offset = 0;

    // Primero la longitud del path
    memcpy(buffer + offset, &path_len, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // Después el path en sí
    memcpy(buffer + offset, p->path, path_len);
    offset += path_len;

    // Finalmente el tamaño
    memcpy(buffer + offset, &(p->tamanio), sizeof(long));
    offset += sizeof(long);

	// Por ultimo el PID
    memcpy(buffer + offset, &(p->PID), sizeof(int));
    offset += sizeof(int);

    return buffer;
}

Proceso* deserializar_proceso(void* buffer,uint32_t path_len) {
    int offset = 0;

    Proceso* p = malloc(sizeof(Proceso));

    p->path = malloc(path_len);
    memcpy(p->path, buffer + offset, path_len);
    offset += path_len;

	printf("el path del proceso es %s\n", p->path); fflush(stdout);
    memcpy(&p->tamanio, buffer + offset, sizeof(long));
    offset += sizeof(long);

	memcpy(&p->PID, buffer + offset, sizeof(int));
    offset += sizeof(int);

    return p;
}
///====================================================================================Proceso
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

	struct addrinfo hints, *servinfo;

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
	// log_info(logger, "Listo para escuchar a mi cliente"); //? Iniciacion de servidor exitosa

	return socket_servidor;
}

int esperar_cliente(int socket_servidor,t_log*logger)
{

	// Aceptamos un nuevo cliente
		int socket_cliente = accept(socket_servidor, NULL, NULL);

	//log_info(logger, "Se conecto un cliente!"); //? Conexion con cliente exitosa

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

void* recibir_buffer(int* size, int socket_cliente) {
    // Primero recibimos el tamaño del buffer
    if (recv(socket_cliente, size, sizeof(int), 0) <= 0) {
        return NULL;
    }

    // Ahora reservamos memoria y recibimos el contenido
    void* buffer = malloc(*size);
    if (recv(socket_cliente, buffer, *size, 0) <= 0) {
        free(buffer);
        return NULL;
    }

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

	int confirmacion = 0;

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

	int RECV = send(fd_conexion, buffer, size, 0);
	printf("Cantidad de bytes send: %d\n", RECV);
	fflush(stdout);
	int cantBytes = recv(fd_conexion, &confirmacion, sizeof(int), MSG_WAITALL);
	printf("Cantidad de bytes: %d\n", cantBytes);
	printf(" y socket: %d\n", fd_conexion);
fflush(stdout);


	free(saludo);
	free(buffer);

	return(confirmacion);
}

 handshake* recibirHandshake(int fd_conexion, char* version){;

	size_t size = sizeof(char[20]) * 4 + sizeof(long); //Tamaño de cada cosa de la struct y el header
	uint8_t* buffer = malloc(size);
	size_t offset = 0;

	int RECV = recv(fd_conexion, buffer, (sizeof(char[20])*4+sizeof(long)), MSG_WAITALL);
	if (RECV == -1) {
    	printf("Error en recv: %s\n", strerror(errno));
	}

fflush(stdout);

	char headerEsperado[20] = "handshake";
	char header[20];
	memcpy(header, buffer + offset, 20 * sizeof(char));
	offset += 20 * sizeof(char);	

	if(strncmp(header, headerEsperado, sizeof(header)) == 0){

			printf("header bien"); fflush(stdout);
		handshake* saludo = malloc(sizeof(handshake));

		memcpy(saludo->identificador, buffer + offset, sizeof(char[20]));
		offset += sizeof(char[20]);

		memcpy(saludo->conexionType, buffer + offset, sizeof(char[20]));
		offset += sizeof(char[20]);

		memcpy(saludo->version, buffer + offset, sizeof(char[20]));
		offset += sizeof(char[20]);

		memcpy(&saludo->timestamp, buffer + offset, sizeof(long));
		offset += sizeof(long);

		free(buffer);

		if(strcmp(saludo->version, version) == 0){
			printf("handshaeke recibido"); fflush(stdout);
			int valor = 1;
			send(fd_conexion, &valor, sizeof(int), 0); //* Todo joya
			return saludo;
		}
		else{
			int valor = -1;
			send(fd_conexion, &valor, sizeof(int), 0); //!No se esta en la misma version, ERROR:-1
			printf("no coincide la version"); fflush(stdout);
			return NULL;
		}
	}

	else{
		int valor = 0;
		printf(" y socket: %d\n", fd_conexion);
fflush(stdout);
		printf("el error aca"); fflush(stdout);
		send(fd_conexion, &valor, sizeof(int), 0); //!No se mando handshake, ERROR:0
		printf("no se mando el handshake"); fflush(stdout);
		free(buffer);
		return NULL;
	}
 }