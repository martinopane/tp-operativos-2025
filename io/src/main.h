#ifndef MAIN_H_
#define MAIN_H_

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include <utils/hello.c>

void conectar_Disp_IO_Kernel(char *nombreIO,t_config *config,t_log *logger);
void procesar_instruccion(unsigned int tiempoUsandoDispositivo);
// void leer_consola(t_log*);

#endif 
