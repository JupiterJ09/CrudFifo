#ifndef DB_UTILS_H
#define DB_UTILS_H

#include <mysql/mysql.h>

// Función para sanitizar strings y prevenir SQL injection
void sanitizar_string(MYSQL *conn, char *dest, const char *src, size_t max_len);

// Función genérica para verificar si existe un registro
int verificar_existencia(MYSQL *conn, const char *tabla, const char *campo_id, 
                         int id, void *datos, size_t tam_datos, 
                         void (*procesar_fila)(MYSQL_ROW, void*));

// Función genérica para eliminar un registro
int eliminar_registro(MYSQL *conn, const char *tabla, const char *campo_id, int id);

// Funciones para procesar filas específicas de cada entidad
void procesar_fila_paciente(MYSQL_ROW fila, void *datos);
void procesar_fila_medico(MYSQL_ROW fila, void *datos);
void procesar_fila_medicamento(MYSQL_ROW fila, void *datos);
void procesar_fila_receta(MYSQL_ROW fila, void *datos);

#endif