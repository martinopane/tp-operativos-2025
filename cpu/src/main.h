#ifndef MAIN_H_
#define MAIN_H_

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include <utils/hello.h>

void *conectar_cpu_memoria(void *arg);
void *conectar_cpu_kernel(void *arg);

// void leer_consola(t_log*);


#endif 
