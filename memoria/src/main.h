#define PEDIR_INSTRUCCION 1

void* atender_cpu(void* args); 
char* obtener_instruccion_mock(int pid, int pc);
void* atender_kernel(void* args);