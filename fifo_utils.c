#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fifo_utils.h"

// Abre los FIFOs para conectarse al servidor
void conectar_servidor(int *fd_servidor, int *fd_cliente) {
    // Abre el FIFO del servidor en modo escritura (cliente escribe aquí)
    *fd_servidor = open(FIFO_SERVER, O_WRONLY);
    if (*fd_servidor == -1) {
        perror("[CLIENTE] Error: No se pudo conectar"); // Muestra error del sistema
        printf("Asegúrate de que el servidor esté ejecutándose.\n");
        exit(1); // Termina el programa con código de error
    }
    
    // Abre el FIFO del cliente en modo lectura (cliente lee respuestas aquí)
    *fd_cliente = open(FIFO_CLIENT, O_RDONLY);
    if (*fd_cliente == -1) {
        perror("[CLIENTE] Error al abrir FIFO cliente");
        close(*fd_servidor); // Cierra el FIFO que sí se abrió
        exit(1);
    }
    
    printf("✓ Conectado al servidor exitosamente\n");
}

// Cierra los FIFOs al desconectarse del servidor
void desconectar_servidor(int fd_servidor, int fd_cliente) {
    close(fd_servidor); // Cierra descriptor de archivo del servidor
    close(fd_cliente);  // Cierra descriptor de archivo del cliente
}

// Envía un mensaje al servidor por el FIFO
int enviar_mensaje(int fd_servidor, Mensaje *msg) {
    // Escribe la estructura completa en el FIFO
    ssize_t bytes_escritos = write(fd_servidor, msg, sizeof(Mensaje));
    
    // Retorna 1 si se escribió correctamente, 0 si hubo error
    return (bytes_escritos == sizeof(Mensaje)) ? 1 : 0;
}

// Recibe un entero del servidor
int recibir_int(int fd_cliente) {
    int valor; // Variable para almacenar el valor recibido
    
    // Lee sizeof(int) bytes del FIFO
    read(fd_cliente, &valor, sizeof(int));
    
    return valor; // Retorna el valor leído
}

// Función genérica para verificar si existe una entidad
int verificar_existencia(int fd_servidor, int fd_cliente, 
                         const char *entidad, int id, void *datos, size_t tam_datos) {
    Mensaje msg; // Estructura para el mensaje
    int existe;  // Variable para almacenar si existe o no
    
    // Configura el mensaje de verificación
    strcpy(msg.operacion, "VERIFY");    // Operación VERIFY
    strcpy(msg.entidad, entidad);       // Copia el nombre de la entidad
    msg.id = id;                        // Copia el ID a verificar
    
    // Envía mensaje al servidor
    enviar_mensaje(fd_servidor, &msg);
    
    // Lee la respuesta (1 = existe, 0 = no existe)
    existe = recibir_int(fd_cliente);
    
    // Si existe y se proporcionó buffer para datos, lee los datos
    if (existe && datos != NULL && tam_datos > 0) {
        read(fd_cliente, datos, tam_datos);
    }
    
    return existe; // Retorna 1 si existe, 0 si no
}