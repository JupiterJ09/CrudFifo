#include "db_utils.h"
#include "hospital_common.h"
#include <string.h>
#include <stdio.h>

void sanitizar_string(MYSQL *conn, char *dest, const char *src, size_t max_len) {
    size_t len = strlen(src);
    if (len > max_len - 1) len = max_len - 1;
    mysql_real_escape_string(conn, dest, src, len);
}

int verificar_existencia(MYSQL *conn, const char *tabla, const char *campo_id, 
                         int id, void *datos, size_t tam_datos,
                         void (*procesar_fila)(MYSQL_ROW, void*)) {
    MYSQL_RES *resultado; 
    MYSQL_ROW fila;       
    char query[300];      
    int existe = 0;       
    
    sprintf(query, "SELECT * FROM %s WHERE %s=%d", tabla, campo_id, id);
    
    if (mysql_query(conn, query) == 0) {
        resultado = mysql_store_result(conn);
        
        if (mysql_num_rows(resultado) > 0) {
            existe = 1;             
            fila = mysql_fetch_row(resultado); 
            
                       if (procesar_fila != NULL && datos != NULL) {
                procesar_fila(fila, datos);
            }
        }
        mysql_free_result(resultado);
    }
    
    return existe; 
}

int eliminar_registro(MYSQL *conn, const char *tabla, const char *campo_id, int id) {
    char query[300]; 
    sprintf(query, "DELETE FROM %s WHERE %s=%d", tabla, campo_id, id);
    return (mysql_query(conn, query) == 0) ? 1 : 0;
}

void procesar_fila_paciente(MYSQL_ROW fila, void *datos) {
    Paciente *p = (Paciente *)datos; 
    p->num_exp = atoi(fila[0]);      
    strcpy(p->nombre, fila[1]);     
    strcpy(p->apellidos, fila[2]);    
    strcpy(p->fecha_nac, fila[3]);   
    p->edad = atoi(fila[4]);       
    strcpy(p->direccion, fila[5] ? fila[5] : "");
    p->peso = fila[6] ? atof(fila[6]) : 0.0;      
    p->estatura = fila[7] ? atof(fila[7]) : 0.0;  
    p->sexo = fila[8][0];          
}

void procesar_fila_medico(MYSQL_ROW fila, void *datos) {
    Medico *m = (Medico *)datos;     
    m->num_ced = atoi(fila[0]);      
    strcpy(m->nombre, fila[1]);     
    strcpy(m->apellidos, fila[2]);    
    strcpy(m->fecha_nac, fila[3]);   
    m->edad = atoi(fila[4]);         
    strcpy(m->direccion, fila[5] ? fila[5] : ""); 
    strcpy(m->especialidad, fila[6]); 
}


void procesar_fila_medicamento(MYSQL_ROW fila, void *datos) {
    Medicamento *med = (Medicamento *)datos;
    med->num_med = atoi(fila[0]);            
    strcpy(med->nombre, fila[1]);           
    strcpy(med->descrip, fila[2] ? fila[2] : "");    
    strcpy(med->presentacion, fila[3] ? fila[3] : "");
    strcpy(med->fecha_caducidad, fila[4]);   
    med->cantidad = atoi(fila[5]);         
}


void procesar_fila_receta(MYSQL_ROW fila, void *datos) {
    Receta *r = (Receta *)datos;   
    r->folio = atoi(fila[0]);       
    strcpy(r->fecha_receta, fila[1]); 
    strcpy(r->lugar, fila[2]);     
    r->num_exp = atoi(fila[3]);     
    r->num_ced = atoi(fila[4]);    
}