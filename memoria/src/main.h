

void* atender_cpu(void* args); 
char* obtener_instruccion_mock(int pid, int pc);
void* atender_kernel(void* args);
void* aceptar_conexiones_wrapper(void* args);
void aceptar_conexiones(int server_fd, char* version);
bool hay_espacio_en_memoria(long tamanio);
void liberar_memoria(int pid);
