#include <sys/stat.h>     
#include <fcntl.h>       
#include <unistd.h>        
#include <signal.h>       
#include <mysql/mysql.h>  
#include <stdio.h>         
#include <string.h>     
#include "hospital_common.h" 
#include "db_utils.h"      

MYSQL *conexion = NULL;   

void limpiar_fifos() {
    unlink(FIFO_SERVER);   
    unlink(FIFO_CLIENT);   
}

void manejador_senal(int sig) {
    printf("\n[SERVIDOR] Cerrando servidor...\n"); 
    if (conexion) mysql_close(conexion);           
    limpiar_fifos();                              
    exit(0);                                       
}

int conectar_db() {
    conexion = mysql_init(NULL);  
    
    const char* servidor = "localhost";        
    const char* usuario = "root";              
    const char* password = "Contraseña&123";  
    const char* base_datos = "hospital_db";    
    unsigned int puerto = 3306;           
    
    printf("[SERVIDOR] Conectando a MySQL...\n");
    
    if (!mysql_real_connect(conexion, servidor, usuario, password, 
                           base_datos, puerto, NULL, 0)) {
        fprintf(stderr, "[SERVIDOR] Error MySQL: %s\n", mysql_error(conexion));
        return 0;
    }
    
    mysql_set_character_set(conexion, "utf8");
    printf("[SERVIDOR] Conexión exitosa a la base de datos\n");
    return 1; 
}

void inicializar_servidor() {
    signal(SIGINT, manejador_senal); 
    signal(SIGTERM, manejador_senal); 
    
    limpiar_fifos();
    
    // Crea el FIFO del servidor (cliente escribe, servidor lee)
    if (mkfifo(FIFO_SERVER, 0666) == -1) {
        perror("[SERVIDOR] Error al crear FIFO servidor");
        exit(1); 
    }
    
    // Crea el FIFO del cliente (servidor escribe, cliente lee)
    if (mkfifo(FIFO_CLIENT, 0666) == -1) {
        perror("[SERVIDOR] Error al crear FIFO cliente");
        exit(1); 
    }
    
    printf("[SERVIDOR] FIFOs creados exitosamente\n");
}

void crear_paciente(Paciente *p, int fd_cliente) {
    char query[2000];          
    char nombre_safe[102];     
    char apellidos_safe[202]; 
    char direccion_safe[402];  
    int resultado = 0;         
    
    sanitizar_string(conexion, nombre_safe, p->nombre, sizeof(nombre_safe));
    sanitizar_string(conexion, apellidos_safe, p->apellidos, sizeof(apellidos_safe));
    sanitizar_string(conexion, direccion_safe, p->direccion, sizeof(direccion_safe));
    
    sprintf(query, 
        "INSERT INTO PACIENTE (num_exp, nombre, apellidos, fecha_nac, direccion, peso, estatura, sexo) "
        "VALUES (%d, '%s', '%s', '%s', '%s', %.2f, %.2f, '%c')",
        p->num_exp, nombre_safe, apellidos_safe, p->fecha_nac, 
        direccion_safe, p->peso, p->estatura, p->sexo);
    
    if (mysql_query(conexion, query) == 0) {
        resultado = 1; 
        printf("[SERVIDOR] Paciente creado: %d - %s %s\n", 
               p->num_exp, p->nombre, p->apellidos);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void verificar_paciente(int num_exp, int fd_cliente) {
    Paciente p;   
    int existe;   
    
    existe = verificar_existencia(conexion, "PACIENTE", "num_exp", num_exp, 
                                   &p, sizeof(Paciente), procesar_fila_paciente);
    
    write(fd_cliente, &existe, sizeof(int));
    
    if (existe) {
        write(fd_cliente, &p, sizeof(Paciente));
    }
    
    printf("[SERVIDOR] Verificación paciente %d: %s\n", 
           num_exp, existe ? "EXISTE" : "NO EXISTE");
}

void leer_pacientes(int fd_cliente) {
    MYSQL_RES *resultado; 
    MYSQL_ROW fila;      
    int count = 0;        
    Paciente p;           
    
    if (mysql_query(conexion, "SELECT * FROM PACIENTE")) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado); 
    write(fd_cliente, &count, sizeof(int));
    while ((fila = mysql_fetch_row(resultado))) {
        procesar_fila_paciente(fila, &p);
        write(fd_cliente, &p, sizeof(Paciente));
    }
    
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviados %d pacientes\n", count);
}

void actualizar_paciente(Paciente *p, int fd_cliente) {
    char query[2000];     
    char campos[1500] = ""; 
    char nombre_safe[102], apellidos_safe[202], direccion_safe[402]; 
    int primer_campo = 1; 
    int resultado = 0;   
    
    if (strlen(p->nombre) > 0) {
        sanitizar_string(conexion, nombre_safe, p->nombre, sizeof(nombre_safe));
        if (!primer_campo) strcat(campos, ", "); 
        char temp[300];
        sprintf(temp, "nombre='%s'", nombre_safe);
        strcat(campos, temp);    
        primer_campo = 0;        
    }
    
    if (strlen(p->apellidos) > 0) {
        sanitizar_string(conexion, apellidos_safe, p->apellidos, sizeof(apellidos_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[300];
        sprintf(temp, "apellidos='%s'", apellidos_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (p->peso > 0) {
        if (!primer_campo) strcat(campos, ", ");
        char temp[50];
        sprintf(temp, "peso=%.2f", p->peso);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (p->estatura > 0) {
        if (!primer_campo) strcat(campos, ", ");
        char temp[50];
        sprintf(temp, "estatura=%.2f", p->estatura);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (strlen(p->direccion) > 0) {
        sanitizar_string(conexion, direccion_safe, p->direccion, sizeof(direccion_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[450];
        sprintf(temp, "direccion='%s'", direccion_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (!primer_campo) {
        sprintf(query, "UPDATE PACIENTE SET %s WHERE num_exp=%d", campos, p->num_exp);
        
        if (mysql_query(conexion, query) == 0) {
            resultado = 1;
            printf("[SERVIDOR] Paciente actualizado: %d\n", p->num_exp);
        } else {
            fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
        }
    } else {
        resultado = 0;
        printf("[SERVIDOR] No hay campos para actualizar\n");
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void eliminar_paciente(int num_exp, int fd_cliente) {
    int resultado; 
    
    resultado = eliminar_registro(conexion, "PACIENTE", "num_exp", num_exp);
    
    if (resultado) {
        printf("[SERVIDOR] Paciente eliminado: %d\n", num_exp);
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void crear_telefono(Telefono *t, int fd_cliente) {
    char query[600];           
    char telefono_safe[42];    
    char tipo_safe[42];        
    int resultado = 0;         
    
    sanitizar_string(conexion, telefono_safe, t->telefono, sizeof(telefono_safe));
    sanitizar_string(conexion, tipo_safe, t->tipo_telefono, sizeof(tipo_safe));
    
    sprintf(query, 
        "INSERT INTO TELEFONOS (num_exp, telefono, tipo_telefono) VALUES (%d, '%s', '%s')",
        t->num_exp, telefono_safe, tipo_safe);
    
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Teléfono creado para paciente: %d\n", t->num_exp);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void leer_telefonos(int num_exp, int fd_cliente) {
    MYSQL_RES *resultado; 
    MYSQL_ROW fila;      
    int count = 0;       
    Telefono t;           
    char query[500];      
    
    sprintf(query, "SELECT * FROM TELEFONOS WHERE num_exp=%d", num_exp);
    
    if (mysql_query(conexion, query)) {
        write(fd_cliente, &count, sizeof(int)); 
        return;
    }
    
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    write(fd_cliente, &count, sizeof(int));
    
    while ((fila = mysql_fetch_row(resultado))) {
        t.id_telefono = atoi(fila[0]);     
        t.num_exp = atoi(fila[1]);          
        strcpy(t.telefono, fila[2]);         
        strcpy(t.tipo_telefono, fila[3]);    
        
        write(fd_cliente, &t, sizeof(Telefono));
    }
    
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviados %d teléfonos\n", count);
}

void eliminar_telefono(int id_telefono, int fd_cliente) {
    int resultado; 
    
    resultado = eliminar_registro(conexion, "TELEFONOS", "id_telefono", id_telefono);
    
    if (resultado) {
        printf("[SERVIDOR] Teléfono eliminado: %d\n", id_telefono);
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}


void verificar_medico(int num_ced, int fd_cliente) {
    Medico m;      
    int existe;    

    existe = verificar_existencia(conexion, "MEDICO", "num_ced", num_ced, 
                                   &m, sizeof(Medico), procesar_fila_medico);
    
    write(fd_cliente, &existe, sizeof(int));
    if (existe) {
        write(fd_cliente, &m, sizeof(Medico));
    }
    
    printf("[SERVIDOR] Verificación médico %d: %s\n", 
           num_ced, existe ? "EXISTE" : "NO EXISTE");
}

void crear_medico(Medico *m, int fd_cliente) {
    char query[2000];             
    char nombre_safe[102];        
    char apellidos_safe[202];
    char direccion_safe[402];
    char especialidad_safe[102];
    int resultado = 0;           
    
    sanitizar_string(conexion, nombre_safe, m->nombre, sizeof(nombre_safe));
    sanitizar_string(conexion, apellidos_safe, m->apellidos, sizeof(apellidos_safe));
    sanitizar_string(conexion, direccion_safe, m->direccion, sizeof(direccion_safe));
    sanitizar_string(conexion, especialidad_safe, m->especialidad, sizeof(especialidad_safe));
    
    sprintf(query, 
        "INSERT INTO MEDICO (num_ced, nombre, apellidos, fecha_nac, direccion, especialidad) "
        "VALUES (%d, '%s', '%s', '%s', '%s', '%s')",
        m->num_ced, nombre_safe, apellidos_safe, m->fecha_nac, 
        direccion_safe, especialidad_safe);
    
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Médico creado: %d - %s %s\n", 
               m->num_ced, m->nombre, m->apellidos);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void leer_medicos(int fd_cliente) {
    MYSQL_RES *resultado; 
    MYSQL_ROW fila;       
    int count = 0;       
    Medico m;           
    
   
    if (mysql_query(conexion, "SELECT * FROM MEDICO")) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
   
    write(fd_cliente, &count, sizeof(int));
    
    
    while ((fila = mysql_fetch_row(resultado))) {
        procesar_fila_medico(fila, &m); 
        write(fd_cliente, &m, sizeof(Medico)); 
    }

    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviados %d médicos\n", count);
}

void actualizar_medico(Medico *m, int fd_cliente) {
    char query[2000];      
    char campos[1500] = ""; 
    char nombre_safe[102], apellidos_safe[202]; 
    char direccion_safe[402], especialidad_safe[102];
    int primer_campo = 1;  
    int resultado = 0;    
    
    if (strlen(m->nombre) > 0) {
        sanitizar_string(conexion, nombre_safe, m->nombre, sizeof(nombre_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[300];
        sprintf(temp, "nombre='%s'", nombre_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (strlen(m->apellidos) > 0) {
        sanitizar_string(conexion, apellidos_safe, m->apellidos, sizeof(apellidos_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[300];
        sprintf(temp, "apellidos='%s'", apellidos_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (strlen(m->direccion) > 0) {
        sanitizar_string(conexion, direccion_safe, m->direccion, sizeof(direccion_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[450];
        sprintf(temp, "direccion='%s'", direccion_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (strlen(m->especialidad) > 0) {
        sanitizar_string(conexion, especialidad_safe, m->especialidad, sizeof(especialidad_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[150];
        sprintf(temp, "especialidad='%s'", especialidad_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (!primer_campo) {
        sprintf(query, "UPDATE MEDICO SET %s WHERE num_ced=%d", campos, m->num_ced);
        
        if (mysql_query(conexion, query) == 0) {
            resultado = 1;
            printf("[SERVIDOR] Médico actualizado: %d\n", m->num_ced);
        } else {
            fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
        }
    } else {
        resultado = 0;
        printf("[SERVIDOR] No hay campos para actualizar\n");
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void eliminar_medico(int num_ced, int fd_cliente) {
    int resultado; 
    
    resultado = eliminar_registro(conexion, "MEDICO", "num_ced", num_ced);
    
    if (resultado) {
        printf("[SERVIDOR] Médico eliminado: %d\n", num_ced);
    }
    write(fd_cliente, &resultado, sizeof(int));
}

void asignar_medico_paciente(PacienteMedico *pm, int fd_cliente) {
    char query[600];       
    char estado_safe[42];   
    int resultado = 0;     
    
    sanitizar_string(conexion, estado_safe, pm->estado, sizeof(estado_safe));
    
    sprintf(query, 
        "INSERT INTO PACIENTE_MEDICO (num_exp, num_ced, fecha_asignacion, estado) "
        "VALUES (%d, %d, '%s', '%s')",
        pm->num_exp, pm->num_ced, pm->fecha_asignacion, estado_safe);
    
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Médico %d asignado a paciente %d\n", 
               pm->num_ced, pm->num_exp);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void leer_asignaciones(int fd_cliente) {
    MYSQL_RES *resultado;  
    MYSQL_ROW fila;        
    int count = 0;       
    PacienteMedico pm;    
    
    if (mysql_query(conexion, "SELECT * FROM PACIENTE_MEDICO")) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    write(fd_cliente, &count, sizeof(int));
    
    while ((fila = mysql_fetch_row(resultado))) {
        pm.id_relacion = atoi(fila[0]);       
        pm.num_exp = atoi(fila[1]);            
        pm.num_ced = atoi(fila[2]);            
        strcpy(pm.fecha_asignacion, fila[3]);   
        strcpy(pm.estado, fila[4]);           
        
        write(fd_cliente, &pm, sizeof(PacienteMedico));
    }
    
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviadas %d asignaciones\n", count);
}

void eliminar_asignacion(int id_relacion, int fd_cliente) {
    int resultado; 
    resultado = eliminar_registro(conexion, "PACIENTE_MEDICO", "id_relacion", id_relacion);
    
    if (resultado) {
        printf("[SERVIDOR] Asignación eliminada: %d\n", id_relacion);
    }
    write(fd_cliente, &resultado, sizeof(int));
}

void verificar_medicamento(int num_med, int fd_cliente) {
    Medicamento med; 
    int existe;   
    existe = verificar_existencia(conexion, "MEDICAMENTOS", "num_med", num_med, 
                                   &med, sizeof(Medicamento), procesar_fila_medicamento);
    
    write(fd_cliente, &existe, sizeof(int));
    if (existe) {
        write(fd_cliente, &med, sizeof(Medicamento));
    }
    
    printf("[SERVIDOR] Verificación medicamento %d: %s\n", 
           num_med, existe ? "EXISTE" : "NO EXISTE");
}

void crear_medicamento(Medicamento *med, int fd_cliente) {
    char query[2000];            
    char nombre_safe[202];       
    char descrip_safe[1002];
    char presentacion_safe[102];
    int resultado = 0;        
    
    sanitizar_string(conexion, nombre_safe, med->nombre, sizeof(nombre_safe));
    sanitizar_string(conexion, descrip_safe, med->descrip, sizeof(descrip_safe));
    sanitizar_string(conexion, presentacion_safe, med->presentacion, sizeof(presentacion_safe));
    
    sprintf(query, 
        "INSERT INTO MEDICAMENTOS (num_med, nombre, descrip, presentacion, fecha_caducidad, cantidad) "
        "VALUES (%d, '%s', '%s', '%s', '%s', %d)",
        med->num_med, nombre_safe, descrip_safe, presentacion_safe, 
        med->fecha_caducidad, med->cantidad);
    
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Medicamento creado: %d - %s\n", med->num_med, med->nombre);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void leer_medicamentos(int fd_cliente) {
    MYSQL_RES *resultado; 
    MYSQL_ROW fila;       
    int count = 0;        
    Medicamento med;      

    if (mysql_query(conexion, "SELECT * FROM MEDICAMENTOS")) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    write(fd_cliente, &count, sizeof(int));
    
    while ((fila = mysql_fetch_row(resultado))) {
        procesar_fila_medicamento(fila, &med);
        write(fd_cliente, &med, sizeof(Medicamento));
    }
    
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviados %d medicamentos\n", count);
}

void actualizar_medicamento(Medicamento *med, int fd_cliente) {
    char query[2000];       
    char campos[1500] = ""; 
    char nombre_safe[202], descrip_safe[1002], presentacion_safe[102]; 
    int primer_campo = 1;   
    int resultado = 0;     
    
    if (strlen(med->nombre) > 0) {
        sanitizar_string(conexion, nombre_safe, med->nombre, sizeof(nombre_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[250];
        sprintf(temp, "nombre='%s'", nombre_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (strlen(med->descrip) > 0) {
        sanitizar_string(conexion, descrip_safe, med->descrip, sizeof(descrip_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[1050];
        sprintf(temp, "descrip='%s'", descrip_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (strlen(med->presentacion) > 0) {
        sanitizar_string(conexion, presentacion_safe, med->presentacion, sizeof(presentacion_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[150];
        sprintf(temp, "presentacion='%s'", presentacion_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (med->cantidad >= 0) {
        if (!primer_campo) strcat(campos, ", ");
        char temp[50];
        sprintf(temp, "cantidad=%d", med->cantidad);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    if (!primer_campo) {
        sprintf(query, "UPDATE MEDICAMENTOS SET %s WHERE num_med=%d", campos, med->num_med);
        
        if (mysql_query(conexion, query) == 0) {
            resultado = 1;
            printf("[SERVIDOR] Medicamento actualizado: %d\n", med->num_med);
        } else {
            fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
        }
    } else {
        resultado = 0;
        printf("[SERVIDOR] No hay campos para actualizar\n");
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void eliminar_medicamento(int num_med, int fd_cliente) {
    int resultado;
    
    resultado = eliminar_registro(conexion, "MEDICAMENTOS", "num_med", num_med);
    
    if (resultado) {
        printf("[SERVIDOR] Medicamento eliminado: %d\n", num_med);
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}


void verificar_receta(int folio, int fd_cliente) {
    Receta r;    
    int existe;  
    
    
    existe = verificar_existencia(conexion, "RECETA", "folio", folio, 
                                   &r, sizeof(Receta), procesar_fila_receta);
    
    
    write(fd_cliente, &existe, sizeof(int));
    if (existe) {
        write(fd_cliente, &r, sizeof(Receta));
    }
    
    printf("[SERVIDOR] Verificación receta %d: %s\n", 
           folio, existe ? "EXISTE" : "NO EXISTE");
}


void crear_receta(Receta *r, int fd_cliente) {
    char query[1000];     
    char lugar_safe[202];  
    int resultado = 0;    
    
    sanitizar_string(conexion, lugar_safe, r->lugar, sizeof(lugar_safe));
    
    sprintf(query, 
        "INSERT INTO RECETA (folio, fecha_receta, lugar, num_exp, num_ced) "
        "VALUES (%d, '%s', '%s', %d, %d)",
        r->folio, r->fecha_receta, lugar_safe, r->num_exp, r->num_ced);
    
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Receta creada: Folio %d\n", r->folio);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void leer_recetas(int fd_cliente) {
    MYSQL_RES *resultado;
    MYSQL_ROW fila;       
    int count = 0;        
    Receta r;             
    
    
    if (mysql_query(conexion, "SELECT * FROM RECETA")) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    write(fd_cliente, &count, sizeof(int));
    
    while ((fila = mysql_fetch_row(resultado))) {
        procesar_fila_receta(fila, &r);
        write(fd_cliente, &r, sizeof(Receta));
    }
    
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviadas %d recetas\n", count);
}

void actualizar_receta(Receta *r, int fd_cliente) {
    char query[1000];      
    char lugar_safe[202];  
    int resultado = 0;     
    
    sanitizar_string(conexion, lugar_safe, r->lugar, sizeof(lugar_safe));
    sprintf(query, "UPDATE RECETA SET lugar='%s' WHERE folio=%d", lugar_safe, r->folio);
    
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Receta actualizada: %d\n", r->folio);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void eliminar_receta(int folio, int fd_cliente) {
    int resultado; 
    
    resultado = eliminar_registro(conexion, "RECETA", "folio", folio);
    
    if (resultado) {
        printf("[SERVIDOR] Receta eliminada: %d\n", folio);
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}


void crear_detalle_receta(DetalleReceta *det, int fd_cliente) {
    char query[1500];        
    char dosis_safe[202];    
    char frecuencia_safe[102];
    char duracion_safe[102];
    int resultado = 0;        
    
    sanitizar_string(conexion, dosis_safe, det->dosis, sizeof(dosis_safe));
    sanitizar_string(conexion, frecuencia_safe, det->frecuencia, sizeof(frecuencia_safe));
    sanitizar_string(conexion, duracion_safe, det->duracion, sizeof(duracion_safe));
    
    sprintf(query, 
        "INSERT INTO DET_RECETA (folio, num_med, cantidad_prescrita, dosis, frecuencia, duracion) "
        "VALUES (%d, %d, %d, '%s', '%s', '%s')",
        det->folio, det->num_med, det->cantidad_prescrita, 
        dosis_safe, frecuencia_safe, duracion_safe);
    
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Detalle receta creado para folio: %d\n", det->folio);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}

void leer_detalles_receta(int folio, int fd_cliente) {
    MYSQL_RES *resultado; 
    MYSQL_ROW fila;       
    int count = 0;        
    DetalleReceta det;    
    char query[500];    
    
    sprintf(query, "SELECT * FROM DET_RECETA WHERE folio=%d", folio);
    
    if (mysql_query(conexion, query)) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    write(fd_cliente, &count, sizeof(int));
    
    while ((fila = mysql_fetch_row(resultado))) {
        det.id_detalle = atoi(fila[0]);           
        det.folio = atoi(fila[1]);                
        det.num_med = atoi(fila[2]);              
        det.cantidad_prescrita = atoi(fila[3]);   
        strcpy(det.dosis, fila[4] ? fila[4] : "");           
        strcpy(det.frecuencia, fila[5] ? fila[5] : "");      
        strcpy(det.duracion, fila[6] ? fila[6] : "");        
        
        write(fd_cliente, &det, sizeof(DetalleReceta));
    }
    
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviados %d detalles de receta\n", count);
}

void eliminar_detalle_receta(int id_detalle, int fd_cliente) {
    int resultado; 
    
    resultado = eliminar_registro(conexion, "DET_RECETA", "id_detalle", id_detalle);
    
    if (resultado) {
        printf("[SERVIDOR] Detalle receta eliminado: %d\n", id_detalle);
    }
    
    write(fd_cliente, &resultado, sizeof(int));
}


void procesar_mensaje(Mensaje *msg, int fd_cliente) {
    if (strcmp(msg->entidad, "PACIENTE") == 0) {
        if (strcmp(msg->operacion, "CREATE") == 0)
            crear_paciente(&msg->datos.paciente, fd_cliente);
        else if (strcmp(msg->operacion, "READ") == 0)
            leer_pacientes(fd_cliente);
        else if (strcmp(msg->operacion, "UPDATE") == 0)
            actualizar_paciente(&msg->datos.paciente, fd_cliente);
        else if (strcmp(msg->operacion, "DELETE") == 0)
            eliminar_paciente(msg->id, fd_cliente);
        else if (strcmp(msg->operacion, "VERIFY") == 0)
            verificar_paciente(msg->id, fd_cliente);
    }
    else if (strcmp(msg->entidad, "TELEFONO") == 0) {
        if (strcmp(msg->operacion, "CREATE") == 0)
            crear_telefono(&msg->datos.telefono, fd_cliente);
        else if (strcmp(msg->operacion, "READ") == 0)
            leer_telefonos(msg->id, fd_cliente);
        else if (strcmp(msg->operacion, "DELETE") == 0)
            eliminar_telefono(msg->id, fd_cliente);
    }
    else if (strcmp(msg->entidad, "MEDICO") == 0) {
        if (strcmp(msg->operacion, "CREATE") == 0)
            crear_medico(&msg->datos.medico, fd_cliente);
        else if (strcmp(msg->operacion, "READ") == 0)
            leer_medicos(fd_cliente);
        else if (strcmp(msg->operacion, "UPDATE") == 0)
            actualizar_medico(&msg->datos.medico, fd_cliente);
        else if (strcmp(msg->operacion, "DELETE") == 0)
            eliminar_medico(msg->id, fd_cliente);
        else if (strcmp(msg->operacion, "VERIFY") == 0)
            verificar_medico(msg->id, fd_cliente);
    }
    else if (strcmp(msg->entidad, "PACIENTE_MEDICO") == 0) {
        if (strcmp(msg->operacion, "CREATE") == 0)
            asignar_medico_paciente(&msg->datos.pac_med, fd_cliente);
        else if (strcmp(msg->operacion, "READ") == 0)
            leer_asignaciones(fd_cliente);
        else if (strcmp(msg->operacion, "DELETE") == 0)
            eliminar_asignacion(msg->id, fd_cliente);
    }
    else if (strcmp(msg->entidad, "MEDICAMENTO") == 0) {
        if (strcmp(msg->operacion, "CREATE") == 0)
            crear_medicamento(&msg->datos.medicamento, fd_cliente);
        else if (strcmp(msg->operacion, "READ") == 0)
            leer_medicamentos(fd_cliente);
        else if (strcmp(msg->operacion, "UPDATE") == 0)
            actualizar_medicamento(&msg->datos.medicamento, fd_cliente);
        else if (strcmp(msg->operacion, "DELETE") == 0)
            eliminar_medicamento(msg->id, fd_cliente);
        else if (strcmp(msg->operacion, "VERIFY") == 0)
            verificar_medicamento(msg->id, fd_cliente);
    }
    else if (strcmp(msg->entidad, "RECETA") == 0) {
        if (strcmp(msg->operacion, "CREATE") == 0)
            crear_receta(&msg->datos.receta, fd_cliente);
        else if (strcmp(msg->operacion, "READ") == 0)
            leer_recetas(fd_cliente);
        else if (strcmp(msg->operacion, "UPDATE") == 0)
            actualizar_receta(&msg->datos.receta, fd_cliente);
        else if (strcmp(msg->operacion, "DELETE") == 0)
            eliminar_receta(msg->id, fd_cliente);
        else if (strcmp(msg->operacion, "VERIFY") == 0)
            verificar_receta(msg->id, fd_cliente);
    }
    else if (strcmp(msg->entidad, "DET_RECETA") == 0) {
        if (strcmp(msg->operacion, "CREATE") == 0)
            crear_detalle_receta(&msg->datos.detalle, fd_cliente);
        else if (strcmp(msg->operacion, "READ") == 0)
            leer_detalles_receta(msg->id, fd_cliente);
        else if (strcmp(msg->operacion, "DELETE") == 0)
            eliminar_detalle_receta(msg->id, fd_cliente);
    }
    else if (strcmp(msg->operacion, "EXIT") == 0) {
        int resultado = 1; 
        write(fd_cliente, &resultado, sizeof(int));
        printf("[SERVIDOR] Cliente desconectado\n");
    }
}


int main() {
    int fd_servidor, fd_cliente; 
    Mensaje msg;                 
    
    printf("╔════════════════════════════════════╗\n");
    printf("║  SERVIDOR HOSPITAL - Iniciando...  ║\n");
    printf("╚════════════════════════════════════╝\n\n");
    
    if (!conectar_db()) {
        printf("[SERVIDOR] No se pudo conectar a MySQL\n");
        return 1; 
    }
    
    inicializar_servidor();
    printf("[SERVIDOR] Esperando conexiones...\n\n");
    
    while (1) {
        fd_servidor = open(FIFO_SERVER, O_RDONLY);
        if (fd_servidor == -1) continue; 
        
        fd_cliente = open(FIFO_CLIENT, O_WRONLY);
        if (fd_cliente == -1) {
            close(fd_servidor); 
            continue;          
        }
        
        while (read(fd_servidor, &msg, sizeof(Mensaje)) > 0) {
            procesar_mensaje(&msg, fd_cliente);
            
            if (strcmp(msg.operacion, "EXIT") == 0) break;
        }
        
        // Cierra los FIFOs para este cliente
        close(fd_servidor);
        close(fd_cliente);
    }
    
    mysql_close(conexion); 
    limpiar_fifos();       
    return 0;             
}