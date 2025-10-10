#include "db_utils.h"
#include "hospital_common.h"
#include <string.h>
#include <stdio.h>

// Sanitiza strings para prevenir SQL injection
void sanitizar_string(MYSQL *conn, char *dest, const char *src, size_t max_len) {
    // Calcula la longitud real del string de origen
    size_t len = strlen(src);
    // Si excede el máximo permitido, ajusta la longitud
    if (len > max_len - 1) len = max_len - 1;
    
    // Escapa caracteres especiales de SQL usando función de MySQL
    mysql_real_escape_string(conn, dest, src, len);
}

// Función genérica para verificar existencia de cualquier registro
int verificar_existencia(MYSQL *conn, const char *tabla, const char *campo_id, 
                         int id, void *datos, size_t tam_datos,
                         void (*procesar_fila)(MYSQL_ROW, void*)) {
    MYSQL_RES *resultado; // Puntero para almacenar resultados de la consulta
    MYSQL_ROW fila;       // Puntero para almacenar una fila del resultado
    char query[300];      // Buffer para construir la consulta SQL
    int existe = 0;       // Bandera: 0 = no existe, 1 = existe
    
    // Construye la consulta SELECT para verificar existencia
    sprintf(query, "SELECT * FROM %s WHERE %s=%d", tabla, campo_id, id);
    
    // Ejecuta la consulta en MySQL
    if (mysql_query(conn, query) == 0) {
        // Almacena el resultado de la consulta
        resultado = mysql_store_result(conn);
        
        // Verifica si se encontró al menos un registro
        if (mysql_num_rows(resultado) > 0) {
            existe = 1;              // Marca que el registro existe
            fila = mysql_fetch_row(resultado); // Obtiene la primera fila
            
            // Si se proporcionó función procesadora, úsala para llenar datos
            if (procesar_fila != NULL && datos != NULL) {
                procesar_fila(fila, datos);
            }
        }
        // Libera la memoria del resultado
        mysql_free_result(resultado);
    }
    
    return existe; // Retorna 1 si existe, 0 si no
}

// Función genérica para eliminar cualquier registro
int eliminar_registro(MYSQL *conn, const char *tabla, const char *campo_id, int id) {
    char query[300]; // Buffer para la consulta SQL
    
    // Construye la consulta DELETE
    sprintf(query, "DELETE FROM %s WHERE %s=%d", tabla, campo_id, id);
    
    // Ejecuta y retorna 1 si fue exitoso, 0 si falló
    return (mysql_query(conn, query) == 0) ? 1 : 0;
}

// Procesa una fila de PACIENTE y llena la estructura
void procesar_fila_paciente(MYSQL_ROW fila, void *datos) {
    Paciente *p = (Paciente *)datos; // Convierte el puntero void a Paciente
    p->num_exp = atoi(fila[0]);      // Convierte string a entero
    strcpy(p->nombre, fila[1]);       // Copia el nombre
    strcpy(p->apellidos, fila[2]);    // Copia los apellidos
    strcpy(p->fecha_nac, fila[3]);    // Copia fecha de nacimiento
    p->edad = atoi(fila[4]);          // Convierte edad a entero
    strcpy(p->direccion, fila[5] ? fila[5] : ""); // Si es NULL, asigna string vacío
    p->peso = fila[6] ? atof(fila[6]) : 0.0;      // Convierte peso a float
    p->estatura = fila[7] ? atof(fila[7]) : 0.0;  // Convierte estatura a float
    p->sexo = fila[8][0];             // Toma el primer carácter
}

// Procesa una fila de MEDICO y llena la estructura
void procesar_fila_medico(MYSQL_ROW fila, void *datos) {
    Medico *m = (Medico *)datos;     // Convierte el puntero void a Medico
    m->num_ced = atoi(fila[0]);       // Número de cédula
    strcpy(m->nombre, fila[1]);       // Nombre del médico
    strcpy(m->apellidos, fila[2]);    // Apellidos
    strcpy(m->fecha_nac, fila[3]);    // Fecha de nacimiento
    m->edad = atoi(fila[4]);          // Edad
    strcpy(m->direccion, fila[5] ? fila[5] : ""); // Dirección
    strcpy(m->especialidad, fila[6]); // Especialidad médica
}

// Procesa una fila de MEDICAMENTO y llena la estructura
void procesar_fila_medicamento(MYSQL_ROW fila, void *datos) {
    Medicamento *med = (Medicamento *)datos; // Convierte a Medicamento
    med->num_med = atoi(fila[0]);            // Número de medicamento
    strcpy(med->nombre, fila[1]);            // Nombre comercial
    strcpy(med->descrip, fila[2] ? fila[2] : "");     // Descripción
    strcpy(med->presentacion, fila[3] ? fila[3] : ""); // Presentación (tabletas, jarabe, etc.)
    strcpy(med->fecha_caducidad, fila[4]);   // Fecha de vencimiento
    med->cantidad = atoi(fila[5]);           // Cantidad en stock
}

// Procesa una fila de RECETA y llena la estructura
void procesar_fila_receta(MYSQL_ROW fila, void *datos) {
    Receta *r = (Receta *)datos;   // Convierte a Receta
    r->folio = atoi(fila[0]);       // Número de folio
    strcpy(r->fecha_receta, fila[1]); // Fecha de emisión
    strcpy(r->lugar, fila[2]);      // Lugar de emisión
    r->num_exp = atoi(fila[3]);     // Expediente del paciente
    r->num_ced = atoi(fila[4]);     // Cédula del médico
}