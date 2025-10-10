#ifndef FIFO_UTILS_H
#define FIFO_UTILS_H

#include "hospital_common.h"

// Conexión y desconexión
void conectar_servidor(int *fd_servidor, int *fd_cliente); // Abre los FIFOs
void desconectar_servidor(int fd_servidor, int fd_cliente); // Cierra los FIFOs

// Funciones de comunicación genéricas
int enviar_mensaje(int fd_servidor, Mensaje *msg); // Envía mensaje al servidor
int recibir_int(int fd_cliente);                    // Recibe un entero
int verificar_existencia(int fd_servidor, int fd_cliente, 
                         const char *entidad, int id, void *datos, size_t tam_datos);

#endif