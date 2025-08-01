#include "utilsConexiones.h"
#include "../main.h"

void *conectar_cpu_memoria(void *arg){

    char* ipMemoria;
    char* puertoMemoria;
       

    ipMemoria = config_get_string_value(arg, "IP_MEMORIA");
    
    puertoMemoria = config_get_string_value(arg, "PUERTO_MEMORIA");
    //printf("IP Memoria: %s\n", ipMemoria);
    //printf("Puerto Memoria: %s\n", puertoMemoria);  

    conexionMemoria = crear_conexion(ipMemoria, puertoMemoria);
    int confirmacion = mandarHandshake("CPU","bidireccional",ver,conexionMemoria);
    switch (confirmacion) {
        case 1:
            //printf("Conexion exitosa!!!\n");
            break;
        case 0:
            //printf("Esta mal el header\n");
            break;
        case -1:
            //printf("Versiones incompatibles\n");
            break;
        default:
            //printf("Error exception: Error desconocido a la hora de mandar el handshake\n");
            break;
    }
    obtener_tamanio_pagina_desde_memoria();
    uint32_t cod_op = ESPERAR_PROCESO; 
    send(conexionMemoria, &cod_op, sizeof(uint32_t), 0);


    return NULL;
}



void *conectar_cpu_kernel_interrupt(void *arg){

    char* ipKernel;
    char* puertoKernelInterrupt;

    ipKernel = config_get_string_value(arg, "IP_KERNEL");
    puertoKernelInterrupt = config_get_string_value(arg, "PUERTO_KERNEL_INTERRUPT");
    

    conexionKernelInterrupt = crear_conexion(ipKernel, puertoKernelInterrupt);

    //paquete(conexionKernel);
    //printf("mandar a interrupt");
    //fflush(stdout);
    int confirmacion = mandarHandshake("CPU","Bidireccional",ver,conexionKernelInterrupt);
    switch (confirmacion) {
        case 1:
            //printf("Conexion exitosa!!!\n");
            break;
        case 0:
            //printf("Esta mal el header\n");
            break;
        case -1:
            //printf("Versiones incompatibles\n");
            break;
        default:
            //printf("Error exception: Error desconocido a la hora de mandar el handshake\n");
            break;
    }

    //liberar_conexion(conexionKernelInterrupt);

    return NULL;
}

void *conectar_cpu_kernel_dispatch(void *arg) {
    
    char* ipKernel = config_get_string_value(arg, "IP_KERNEL");
    char* puertoKernelDispatch = config_get_string_value(arg, "PUERTO_KERNEL_DISPATCH");

    //printf("mandar a dispatch");
    //fflush(stdout);
    conexionKernelDispatch = crear_conexion(ipKernel, puertoKernelDispatch);

    int confirmacion = mandarHandshake("CPU", "Bidireccional", ver, conexionKernelDispatch);
    switch (confirmacion) {
        case 1:
            //printf("Conexión con Kernel (dispatch) exitosa!!!\n");
            break;
        case 0:
            //printf("Header inválido\n");
            return NULL;
        case -1:
            //printf("Versiones incompatibles\n");
            return NULL;
        default:
            //printf("Error desconocido al hacer handshake con Kernel (dispatch)\n");
            return NULL;
    }

    
    while (1) {
        int pid;
        int pc;

        if (recv(conexionKernelDispatch, &pid, sizeof(int), 0) <= 0) {
            //log_error(loggerCpu, "Fallo al recibir PID.");
            break;
        }

        if (recv(conexionKernelDispatch, &pc, sizeof(int), 0) <= 0) {
            //log_error(loggerCpu, "Fallo al recibir PC.");
            break;
        }

        //log_info(loggerCpu, "Recibí PID: %d y PC: %d", pid, pc);

        ejecutar_ciclo_instruccion(pid, pc, conexionKernelDispatch);
    }

    
    return NULL;
}
