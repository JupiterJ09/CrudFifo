#include <sys/stat.h>      // Para mkfifo() y permisos de archivos
#include <fcntl.h>         // Para open() y constantes O_RDONLY, O_WRONLY
#include <unistd.h>        // Para read(), write(), close()
#include <signal.h>        // Para manejo de señales (SIGINT, SIGTERM)
#include <mysql/mysql.h>   // Para todas las funciones de MySQL
#include <stdio.h>         // Para printf(), fprintf()
#include <string.h>        // Para strcpy(), strcmp(), strlen()
#include "hospital_common.h" // Estructuras compartidas con el cliente
#include "db_utils.h"      // Funciones utilitarias de base de datos

// ========== VARIABLES GLOBALES ==========
MYSQL *conexion = NULL;    // Puntero a la conexión MySQL (accesible en todo el programa)

// ========== FUNCIONES DE INICIALIZACIÓN Y LIMPIEZA ==========

// Elimina los archivos FIFO del sistema de archivos
void limpiar_fifos() {
    unlink(FIFO_SERVER);   // Elimina el FIFO del servidor si existe
    unlink(FIFO_CLIENT);   // Elimina el FIFO del cliente si existe
}

// Manejador de señales para cerrar el servidor ordenadamente
void manejador_senal(int sig) {
    printf("\n[SERVIDOR] Cerrando servidor...\n"); // Mensaje de despedida
    if (conexion) mysql_close(conexion);           // Cierra la conexión MySQL si está abierta
    limpiar_fifos();                               // Elimina los archivos FIFO
    exit(0);                                       // Termina el programa exitosamente
}

// Establece conexión con la base de datos MySQL
int conectar_db() {
    conexion = mysql_init(NULL);  // Inicializa la estructura de conexión MySQL
    
    // Parámetros de conexión (cámbialos según tu configuración)
    const char* servidor = "localhost";        // Servidor MySQL (puede ser IP remota)
    const char* usuario = "root";              // Usuario de MySQL
    const char* password = "Contraseña&123";   // Contraseña del usuario
    const char* base_datos = "hospital_db";    // Nombre de la base de datos
    unsigned int puerto = 3306;                // Puerto de MySQL (por defecto 3306)
    
    printf("[SERVIDOR] Conectando a MySQL...\n"); // Mensaje de estado
    
    // Intenta conectar a MySQL con los parámetros especificados
    if (!mysql_real_connect(conexion, servidor, usuario, password, 
                           base_datos, puerto, NULL, 0)) {
        // Si falla, imprime el error y retorna 0 (falso)
        fprintf(stderr, "[SERVIDOR] Error MySQL: %s\n", mysql_error(conexion));
        return 0;
    }
    
    // Establece el conjunto de caracteres a UTF-8 para soportar acentos
    mysql_set_character_set(conexion, "utf8");
    printf("[SERVIDOR] Conexión exitosa a la base de datos\n");
    return 1; // Retorna 1 (verdadero) indicando éxito
}

// Inicializa los FIFOs (named pipes) para comunicación cliente-servidor
void inicializar_servidor() {
    signal(SIGINT, manejador_senal);  // Captura Ctrl+C para cierre ordenado
    signal(SIGTERM, manejador_senal); // Captura señal de terminación del sistema
    
    limpiar_fifos(); // Elimina FIFOs antiguos si existen
    
    // Crea el FIFO del servidor (cliente escribe, servidor lee)
    if (mkfifo(FIFO_SERVER, 0666) == -1) {
        perror("[SERVIDOR] Error al crear FIFO servidor");
        exit(1); // Termina si no puede crear el FIFO
    }
    
    // Crea el FIFO del cliente (servidor escribe, cliente lee)
    if (mkfifo(FIFO_CLIENT, 0666) == -1) {
        perror("[SERVIDOR] Error al crear FIFO cliente");
        exit(1); // Termina si no puede crear el FIFO
    }
    
    printf("[SERVIDOR] FIFOs creados exitosamente\n");
}

// ========== OPERACIONES CRUD PARA PACIENTES ==========

// Crea un nuevo paciente en la base de datos
void crear_paciente(Paciente *p, int fd_cliente) {
    char query[2000];          // Buffer para la consulta SQL
    char nombre_safe[102];     // Buffer para nombre sanitizado
    char apellidos_safe[202];  // Buffer para apellidos sanitizados
    char direccion_safe[402];  // Buffer para dirección sanitizada
    int resultado = 0;         // Resultado de la operación (0=error, 1=éxito)
    
    // Sanitiza todos los strings para prevenir SQL injection
    sanitizar_string(conexion, nombre_safe, p->nombre, sizeof(nombre_safe));
    sanitizar_string(conexion, apellidos_safe, p->apellidos, sizeof(apellidos_safe));
    sanitizar_string(conexion, direccion_safe, p->direccion, sizeof(direccion_safe));
    
    // Construye la consulta INSERT con los datos sanitizados
    sprintf(query, 
        "INSERT INTO PACIENTE (num_exp, nombre, apellidos, fecha_nac, direccion, peso, estatura, sexo) "
        "VALUES (%d, '%s', '%s', '%s', '%s', %.2f, %.2f, '%c')",
        p->num_exp, nombre_safe, apellidos_safe, p->fecha_nac, 
        direccion_safe, p->peso, p->estatura, p->sexo);
    
    // Ejecuta la consulta
    if (mysql_query(conexion, query) == 0) {
        resultado = 1; // Marca como exitoso
        printf("[SERVIDOR] Paciente creado: %d - %s %s\n", 
               p->num_exp, p->nombre, p->apellidos);
    } else {
        // Si hay error, lo imprime (puede ser clave duplicada, violación de trigger, etc.)
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    // Envía el resultado al cliente (1=éxito, 0=error)
    write(fd_cliente, &resultado, sizeof(int));
}

// Verifica si existe un paciente y devuelve sus datos
void verificar_paciente(int num_exp, int fd_cliente) {
    Paciente p;    // Estructura para almacenar datos del paciente
    int existe;    // Bandera de existencia
    
    // Usa la función genérica de verificación
    existe = verificar_existencia(conexion, "PACIENTE", "num_exp", num_exp, 
                                   &p, sizeof(Paciente), procesar_fila_paciente);
    
    // Envía al cliente si existe o no
    write(fd_cliente, &existe, sizeof(int));
    
    // Si existe, envía también los datos completos del paciente
    if (existe) {
        write(fd_cliente, &p, sizeof(Paciente));
    }
    
    // Log para debugging
    printf("[SERVIDOR] Verificación paciente %d: %s\n", 
           num_exp, existe ? "EXISTE" : "NO EXISTE");
}

// Lee y envía todos los pacientes al cliente
void leer_pacientes(int fd_cliente) {
    MYSQL_RES *resultado; // Puntero para resultados de la consulta
    MYSQL_ROW fila;       // Puntero para cada fila del resultado
    int count = 0;        // Contador de pacientes encontrados
    Paciente p;           // Estructura temporal para cada paciente
    
    // Ejecuta consulta SELECT para obtener todos los pacientes
    if (mysql_query(conexion, "SELECT * FROM PACIENTE")) {
        // Si hay error, envía count=0 al cliente
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    // Almacena el resultado completo de la consulta en memoria
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado); // Obtiene el número de filas
    
    // Envía primero el total de pacientes al cliente
    write(fd_cliente, &count, sizeof(int));
    
    // Itera sobre cada fila del resultado
    while ((fila = mysql_fetch_row(resultado))) {
        // Procesa la fila y llena la estructura Paciente
        procesar_fila_paciente(fila, &p);
        // Envía la estructura al cliente por el FIFO
        write(fd_cliente, &p, sizeof(Paciente));
    }
    
    // Libera la memoria usada por el resultado
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviados %d pacientes\n", count);
}

// Actualiza datos de un paciente existente (solo campos no vacíos)
void actualizar_paciente(Paciente *p, int fd_cliente) {
    char query[2000];      // Buffer para la consulta SQL
    char campos[1500] = ""; // String para acumular campos a actualizar
    char nombre_safe[102], apellidos_safe[202], direccion_safe[402]; // Buffers sanitizados
    int primer_campo = 1;  // Bandera para saber si es el primer campo (para comas)
    int resultado = 0;     // Resultado de la operación
    
    // Solo actualiza el nombre si no está vacío
    if (strlen(p->nombre) > 0) {
        sanitizar_string(conexion, nombre_safe, p->nombre, sizeof(nombre_safe));
        if (!primer_campo) strcat(campos, ", "); // Agrega coma si no es el primero
        char temp[300];
        sprintf(temp, "nombre='%s'", nombre_safe);
        strcat(campos, temp);    // Agrega el campo a la lista
        primer_campo = 0;        // Ya no es el primer campo
    }
    
    // Solo actualiza apellidos si no está vacío
    if (strlen(p->apellidos) > 0) {
        sanitizar_string(conexion, apellidos_safe, p->apellidos, sizeof(apellidos_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[300];
        sprintf(temp, "apellidos='%s'", apellidos_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Solo actualiza peso si es mayor a 0
    if (p->peso > 0) {
        if (!primer_campo) strcat(campos, ", ");
        char temp[50];
        sprintf(temp, "peso=%.2f", p->peso);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Solo actualiza estatura si es mayor a 0
    if (p->estatura > 0) {
        if (!primer_campo) strcat(campos, ", ");
        char temp[50];
        sprintf(temp, "estatura=%.2f", p->estatura);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Solo actualiza dirección si no está vacía
    if (strlen(p->direccion) > 0) {
        sanitizar_string(conexion, direccion_safe, p->direccion, sizeof(direccion_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[450];
        sprintf(temp, "direccion='%s'", direccion_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Si hay al menos un campo para actualizar
    if (!primer_campo) {
        // Construye la consulta UPDATE completa
        sprintf(query, "UPDATE PACIENTE SET %s WHERE num_exp=%d", campos, p->num_exp);
        
        // Ejecuta la consulta
        if (mysql_query(conexion, query) == 0) {
            resultado = 1;
            printf("[SERVIDOR] Paciente actualizado: %d\n", p->num_exp);
        } else {
            fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
        }
    } else {
        // No hay campos para actualizar
        resultado = 0;
        printf("[SERVIDOR] No hay campos para actualizar\n");
    }
    
    // Envía resultado al cliente
    write(fd_cliente, &resultado, sizeof(int));
}

// Elimina un paciente de la base de datos
void eliminar_paciente(int num_exp, int fd_cliente) {
    int resultado; // Resultado de la operación
    
    // Usa la función genérica de eliminación
    resultado = eliminar_registro(conexion, "PACIENTE", "num_exp", num_exp);
    
    // Log de la operación
    if (resultado) {
        printf("[SERVIDOR] Paciente eliminado: %d\n", num_exp);
    }
    
    // Envía resultado al cliente
    write(fd_cliente, &resultado, sizeof(int));
}

// ========== OPERACIONES CRUD PARA TELÉFONOS ==========

// Crea un nuevo teléfono asociado a un paciente
void crear_telefono(Telefono *t, int fd_cliente) {
    char query[600];           // Buffer para consulta SQL
    char telefono_safe[42];    // Buffer para teléfono sanitizado
    char tipo_safe[42];        // Buffer para tipo sanitizado
    int resultado = 0;         // Resultado de la operación
    
    // Sanitiza los strings
    sanitizar_string(conexion, telefono_safe, t->telefono, sizeof(telefono_safe));
    sanitizar_string(conexion, tipo_safe, t->tipo_telefono, sizeof(tipo_safe));
    
    // Construye la consulta INSERT
    sprintf(query, 
        "INSERT INTO TELEFONOS (num_exp, telefono, tipo_telefono) VALUES (%d, '%s', '%s')",
        t->num_exp, telefono_safe, tipo_safe);
    
    // Ejecuta la consulta
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Teléfono creado para paciente: %d\n", t->num_exp);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    // Envía resultado al cliente
    write(fd_cliente, &resultado, sizeof(int));
}

// Lee todos los teléfonos de un paciente específico
void leer_telefonos(int num_exp, int fd_cliente) {
    MYSQL_RES *resultado; // Puntero para resultados
    MYSQL_ROW fila;       // Puntero para cada fila
    int count = 0;        // Contador de teléfonos
    Telefono t;           // Estructura temporal
    char query[500];      // Buffer para consulta
    
    // Construye consulta para obtener solo teléfonos de este paciente
    sprintf(query, "SELECT * FROM TELEFONOS WHERE num_exp=%d", num_exp);
    
    // Ejecuta la consulta
    if (mysql_query(conexion, query)) {
        write(fd_cliente, &count, sizeof(int)); // Si hay error, envía count=0
        return;
    }
    
    // Almacena resultados
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    // Envía el total de teléfonos
    write(fd_cliente, &count, sizeof(int));
    
    // Envía cada teléfono al cliente
    while ((fila = mysql_fetch_row(resultado))) {
        t.id_telefono = atoi(fila[0]);      // ID del teléfono
        t.num_exp = atoi(fila[1]);          // Expediente del paciente
        strcpy(t.telefono, fila[2]);         // Número de teléfono
        strcpy(t.tipo_telefono, fila[3]);    // Tipo (personal, trabajo, etc.)
        
        write(fd_cliente, &t, sizeof(Telefono));
    }
    
    // Libera memoria
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviados %d teléfonos\n", count);
}

// Elimina un teléfono por su ID
void eliminar_telefono(int id_telefono, int fd_cliente) {
    int resultado; // Resultado de la operación
    
    // Usa función genérica de eliminación
    resultado = eliminar_registro(conexion, "TELEFONOS", "id_telefono", id_telefono);
    
    if (resultado) {
        printf("[SERVIDOR] Teléfono eliminado: %d\n", id_telefono);
    }
    
    // Envía resultado al cliente
    write(fd_cliente, &resultado, sizeof(int));
}

// ========== OPERACIONES CRUD PARA MÉDICOS ==========

// Verifica si existe un médico y devuelve sus datos
void verificar_medico(int num_ced, int fd_cliente) {
    Medico m;      // Estructura para datos del médico
    int existe;    // Bandera de existencia
    
    // Usa función genérica de verificación
    existe = verificar_existencia(conexion, "MEDICO", "num_ced", num_ced, 
                                   &m, sizeof(Medico), procesar_fila_medico);
    
    // Envía resultado al cliente
    write(fd_cliente, &existe, sizeof(int));
    if (existe) {
        write(fd_cliente, &m, sizeof(Medico));
    }
    
    printf("[SERVIDOR] Verificación médico %d: %s\n", 
           num_ced, existe ? "EXISTE" : "NO EXISTE");
}

// Crea un nuevo médico en la base de datos
void crear_medico(Medico *m, int fd_cliente) {
    char query[2000];             // Buffer para consulta
    char nombre_safe[102];        // Buffers sanitizados
    char apellidos_safe[202];
    char direccion_safe[402];
    char especialidad_safe[102];
    int resultado = 0;            // Resultado de operación
    
    // Sanitiza todos los strings
    sanitizar_string(conexion, nombre_safe, m->nombre, sizeof(nombre_safe));
    sanitizar_string(conexion, apellidos_safe, m->apellidos, sizeof(apellidos_safe));
    sanitizar_string(conexion, direccion_safe, m->direccion, sizeof(direccion_safe));
    sanitizar_string(conexion, especialidad_safe, m->especialidad, sizeof(especialidad_safe));
    
    // Construye consulta INSERT
    sprintf(query, 
        "INSERT INTO MEDICO (num_ced, nombre, apellidos, fecha_nac, direccion, especialidad) "
        "VALUES (%d, '%s', '%s', '%s', '%s', '%s')",
        m->num_ced, nombre_safe, apellidos_safe, m->fecha_nac, 
        direccion_safe, especialidad_safe);
    
    // Ejecuta consulta
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Médico creado: %d - %s %s\n", 
               m->num_ced, m->nombre, m->apellidos);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    // Envía resultado al cliente
    write(fd_cliente, &resultado, sizeof(int));
}

// Lee y envía todos los médicos al cliente
void leer_medicos(int fd_cliente) {
    MYSQL_RES *resultado; // Puntero para resultados
    MYSQL_ROW fila;       // Puntero para cada fila
    int count = 0;        // Contador de médicos
    Medico m;             // Estructura temporal
    
    // Ejecuta consulta SELECT
    if (mysql_query(conexion, "SELECT * FROM MEDICO")) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    // Almacena resultados
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    // Envía total de médicos
    write(fd_cliente, &count, sizeof(int));
    
    // Envía cada médico
    while ((fila = mysql_fetch_row(resultado))) {
        procesar_fila_medico(fila, &m); // Procesa fila
        write(fd_cliente, &m, sizeof(Medico)); // Envía datos
    }
    
    // Libera memoria
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviados %d médicos\n", count);
}

// Actualiza datos de un médico (solo campos no vacíos)
void actualizar_medico(Medico *m, int fd_cliente) {
    char query[2000];      // Buffer para consulta
    char campos[1500] = ""; // Campos a actualizar
    char nombre_safe[102], apellidos_safe[202]; // Buffers sanitizados
    char direccion_safe[402], especialidad_safe[102];
    int primer_campo = 1;  // Bandera para comas
    int resultado = 0;     // Resultado de operación
    
    // Actualiza nombre si no está vacío
    if (strlen(m->nombre) > 0) {
        sanitizar_string(conexion, nombre_safe, m->nombre, sizeof(nombre_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[300];
        sprintf(temp, "nombre='%s'", nombre_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Actualiza apellidos si no está vacío
    if (strlen(m->apellidos) > 0) {
        sanitizar_string(conexion, apellidos_safe, m->apellidos, sizeof(apellidos_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[300];
        sprintf(temp, "apellidos='%s'", apellidos_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Actualiza dirección si no está vacía
    if (strlen(m->direccion) > 0) {
        sanitizar_string(conexion, direccion_safe, m->direccion, sizeof(direccion_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[450];
        sprintf(temp, "direccion='%s'", direccion_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Actualiza especialidad si no está vacía
    if (strlen(m->especialidad) > 0) {
        sanitizar_string(conexion, especialidad_safe, m->especialidad, sizeof(especialidad_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[150];
        sprintf(temp, "especialidad='%s'", especialidad_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Si hay campos para actualizar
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
    
    // Envía resultado
    write(fd_cliente, &resultado, sizeof(int));
}

// Elimina un médico de la base de datos
void eliminar_medico(int num_ced, int fd_cliente) {
    int resultado; // Resultado de la operación
    
    // Usa función genérica de eliminación
    resultado = eliminar_registro(conexion, "MEDICO", "num_ced", num_ced);
    
    if (resultado) {
        printf("[SERVIDOR] Médico eliminado: %d\n", num_ced);
    }
    
    // Envía resultado
    write(fd_cliente, &resultado, sizeof(int));
}

// ========== OPERACIONES PARA PACIENTE_MEDICO ==========

// Asigna un médico a un paciente
void asignar_medico_paciente(PacienteMedico *pm, int fd_cliente) {
    char query[600];        // Buffer para consulta
    char estado_safe[42];   // Buffer sanitizado para estado
    int resultado = 0;      // Resultado de operación
    
    // Sanitiza el estado
    sanitizar_string(conexion, estado_safe, pm->estado, sizeof(estado_safe));
    
    // Construye consulta INSERT
    sprintf(query, 
        "INSERT INTO PACIENTE_MEDICO (num_exp, num_ced, fecha_asignacion, estado) "
        "VALUES (%d, %d, '%s', '%s')",
        pm->num_exp, pm->num_ced, pm->fecha_asignacion, estado_safe);
    
    // Ejecuta consulta
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Médico %d asignado a paciente %d\n", 
               pm->num_ced, pm->num_exp);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    // Envía resultado
    write(fd_cliente, &resultado, sizeof(int));
}

// Lee todas las asignaciones paciente-médico
void leer_asignaciones(int fd_cliente) {
    MYSQL_RES *resultado;  // Puntero para resultados
    MYSQL_ROW fila;        // Puntero para cada fila
    int count = 0;         // Contador
    PacienteMedico pm;     // Estructura temporal
    
    // Ejecuta consulta SELECT
    if (mysql_query(conexion, "SELECT * FROM PACIENTE_MEDICO")) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    // Almacena resultados
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    // Envía total
    write(fd_cliente, &count, sizeof(int));
    
    // Envía cada asignación
    while ((fila = mysql_fetch_row(resultado))) {
        pm.id_relacion = atoi(fila[0]);        // ID de la relación
        pm.num_exp = atoi(fila[1]);            // Expediente del paciente
        pm.num_ced = atoi(fila[2]);            // Cédula del médico
        strcpy(pm.fecha_asignacion, fila[3]);   // Fecha de asignación
        strcpy(pm.estado, fila[4]);             // Estado (activo/inactivo)
        
        write(fd_cliente, &pm, sizeof(PacienteMedico));
    }
    
    // Libera memoria
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviadas %d asignaciones\n", count);
}

// Elimina una asignación paciente-médico
void eliminar_asignacion(int id_relacion, int fd_cliente) {
    int resultado; // Resultado de operación
    
    // Usa función genérica
    resultado = eliminar_registro(conexion, "PACIENTE_MEDICO", "id_relacion", id_relacion);
    
    if (resultado) {
        printf("[SERVIDOR] Asignación eliminada: %d\n", id_relacion);
    }
    
    // Envía resultado
    write(fd_cliente, &resultado, sizeof(int));
}

// ========== OPERACIONES CRUD PARA MEDICAMENTOS ==========

// Verifica si existe un medicamento y devuelve sus datos
void verificar_medicamento(int num_med, int fd_cliente) {
    Medicamento med; // Estructura para datos
    int existe;      // Bandera
    
    // Usa función genérica
    existe = verificar_existencia(conexion, "MEDICAMENTOS", "num_med", num_med, 
                                   &med, sizeof(Medicamento), procesar_fila_medicamento);
    
    // Envía resultado
    write(fd_cliente, &existe, sizeof(int));
    if (existe) {
        write(fd_cliente, &med, sizeof(Medicamento));
    }
    
    printf("[SERVIDOR] Verificación medicamento %d: %s\n", 
           num_med, existe ? "EXISTE" : "NO EXISTE");
}

// Crea un nuevo medicamento
void crear_medicamento(Medicamento *med, int fd_cliente) {
    char query[2000];            // Buffer para consulta
    char nombre_safe[202];       // Buffers sanitizados
    char descrip_safe[1002];
    char presentacion_safe[102];
    int resultado = 0;           // Resultado
    
    // Sanitiza strings
    sanitizar_string(conexion, nombre_safe, med->nombre, sizeof(nombre_safe));
    sanitizar_string(conexion, descrip_safe, med->descrip, sizeof(descrip_safe));
    sanitizar_string(conexion, presentacion_safe, med->presentacion, sizeof(presentacion_safe));
    
    // Construye consulta
    sprintf(query, 
        "INSERT INTO MEDICAMENTOS (num_med, nombre, descrip, presentacion, fecha_caducidad, cantidad) "
        "VALUES (%d, '%s', '%s', '%s', '%s', %d)",
        med->num_med, nombre_safe, descrip_safe, presentacion_safe, 
        med->fecha_caducidad, med->cantidad);
    
    // Ejecuta
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Medicamento creado: %d - %s\n", med->num_med, med->nombre);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    // Envía resultado
    write(fd_cliente, &resultado, sizeof(int));
}

// Lee todos los medicamentos
void leer_medicamentos(int fd_cliente) {
    MYSQL_RES *resultado; // Puntero resultados
    MYSQL_ROW fila;       // Puntero fila
    int count = 0;        // Contador
    Medicamento med;      // Estructura temporal
    
    // Ejecuta SELECT
    if (mysql_query(conexion, "SELECT * FROM MEDICAMENTOS")) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    // Almacena resultados
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    // Envía total
    write(fd_cliente, &count, sizeof(int));
    
    // Envía cada medicamento
    while ((fila = mysql_fetch_row(resultado))) {
        procesar_fila_medicamento(fila, &med);
        write(fd_cliente, &med, sizeof(Medicamento));
    }
    
    // Libera memoria
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviados %d medicamentos\n", count);
}

// Actualiza un medicamento (solo campos no vacíos)
void actualizar_medicamento(Medicamento *med, int fd_cliente) {
    char query[2000];       // Buffer consulta
    char campos[1500] = ""; // Campos a actualizar
    char nombre_safe[202], descrip_safe[1002], presentacion_safe[102]; // Sanitizados
    int primer_campo = 1;   // Bandera para comas
    int resultado = 0;      // Resultado
    
    // Actualiza nombre si no vacío
    if (strlen(med->nombre) > 0) {
        sanitizar_string(conexion, nombre_safe, med->nombre, sizeof(nombre_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[250];
        sprintf(temp, "nombre='%s'", nombre_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Actualiza descripción si no vacía
    if (strlen(med->descrip) > 0) {
        sanitizar_string(conexion, descrip_safe, med->descrip, sizeof(descrip_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[1050];
        sprintf(temp, "descrip='%s'", descrip_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Actualiza presentación si no vacía
    if (strlen(med->presentacion) > 0) {
        sanitizar_string(conexion, presentacion_safe, med->presentacion, sizeof(presentacion_safe));
        if (!primer_campo) strcat(campos, ", ");
        char temp[150];
        sprintf(temp, "presentacion='%s'", presentacion_safe);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Actualiza cantidad si >= 0 (puede ser 0 para indicar sin stock)
    if (med->cantidad >= 0) {
        if (!primer_campo) strcat(campos, ", ");
        char temp[50];
        sprintf(temp, "cantidad=%d", med->cantidad);
        strcat(campos, temp);
        primer_campo = 0;
    }
    
    // Si hay campos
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
    
    // Envía resultado
    write(fd_cliente, &resultado, sizeof(int));
}

// Elimina un medicamento
void eliminar_medicamento(int num_med, int fd_cliente) {
    int resultado; // Resultado
    
    // Usa función genérica
    resultado = eliminar_registro(conexion, "MEDICAMENTOS", "num_med", num_med);
    
    if (resultado) {
        printf("[SERVIDOR] Medicamento eliminado: %d\n", num_med);
    }
    
    // Envía resultado
    write(fd_cliente, &resultado, sizeof(int));
}

// ========== OPERACIONES CRUD PARA RECETAS ==========

// Verifica si existe una receta
void verificar_receta(int folio, int fd_cliente) {
    Receta r;    // Estructura
    int existe;  // Bandera
    
    // Usa función genérica
    existe = verificar_existencia(conexion, "RECETA", "folio", folio, 
                                   &r, sizeof(Receta), procesar_fila_receta);
    
    // Envía resultado
    write(fd_cliente, &existe, sizeof(int));
    if (existe) {
        write(fd_cliente, &r, sizeof(Receta));
    }
    
    printf("[SERVIDOR] Verificación receta %d: %s\n", 
           folio, existe ? "EXISTE" : "NO EXISTE");
}

// Crea una nueva receta
void crear_receta(Receta *r, int fd_cliente) {
    char query[1000];      // Buffer consulta
    char lugar_safe[202];  // Lugar sanitizado
    int resultado = 0;     // Resultado
    
    // Sanitiza lugar
    sanitizar_string(conexion, lugar_safe, r->lugar, sizeof(lugar_safe));
    
    // Construye consulta
    sprintf(query, 
        "INSERT INTO RECETA (folio, fecha_receta, lugar, num_exp, num_ced) "
        "VALUES (%d, '%s', '%s', %d, %d)",
        r->folio, r->fecha_receta, lugar_safe, r->num_exp, r->num_ced);
    
    // Ejecuta
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Receta creada: Folio %d\n", r->folio);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    // Envía resultado
    write(fd_cliente, &resultado, sizeof(int));
}

// Lee todas las recetas
void leer_recetas(int fd_cliente) {
    MYSQL_RES *resultado; // Resultados
    MYSQL_ROW fila;       // Fila
    int count = 0;        // Contador
    Receta r;             // Estructura temporal
    
    // Ejecuta SELECT
    if (mysql_query(conexion, "SELECT * FROM RECETA")) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    // Almacena
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    // Envía total
    write(fd_cliente, &count, sizeof(int));
    
    // Envía cada receta
    while ((fila = mysql_fetch_row(resultado))) {
        procesar_fila_receta(fila, &r);
        write(fd_cliente, &r, sizeof(Receta));
    }
    
    // Libera
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviadas %d recetas\n", count);
}

// Actualiza el lugar de una receta
void actualizar_receta(Receta *r, int fd_cliente) {
    char query[1000];      // Buffer consulta
    char lugar_safe[202];  // Lugar sanitizado
    int resultado = 0;     // Resultado
    
    // Sanitiza
    sanitizar_string(conexion, lugar_safe, r->lugar, sizeof(lugar_safe));
    
    // Construye UPDATE
    sprintf(query, "UPDATE RECETA SET lugar='%s' WHERE folio=%d", lugar_safe, r->folio);
    
    // Ejecuta
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Receta actualizada: %d\n", r->folio);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    // Envía
    write(fd_cliente, &resultado, sizeof(int));
}

// Elimina una receta
void eliminar_receta(int folio, int fd_cliente) {
    int resultado; // Resultado
    
    // Usa función genérica
    resultado = eliminar_registro(conexion, "RECETA", "folio", folio);
    
    if (resultado) {
        printf("[SERVIDOR] Receta eliminada: %d\n", folio);
    }
    
    // Envía
    write(fd_cliente, &resultado, sizeof(int));
}

// ========== OPERACIONES CRUD PARA DETALLE_RECETA ==========

// Crea un detalle de receta (medicamento en una receta)
void crear_detalle_receta(DetalleReceta *det, int fd_cliente) {
    char query[1500];         // Buffer consulta
    char dosis_safe[202];     // Buffers sanitizados
    char frecuencia_safe[102];
    char duracion_safe[102];
    int resultado = 0;        // Resultado
    
    // Sanitiza strings
    sanitizar_string(conexion, dosis_safe, det->dosis, sizeof(dosis_safe));
    sanitizar_string(conexion, frecuencia_safe, det->frecuencia, sizeof(frecuencia_safe));
    sanitizar_string(conexion, duracion_safe, det->duracion, sizeof(duracion_safe));
    
    // Construye INSERT
    sprintf(query, 
        "INSERT INTO DET_RECETA (folio, num_med, cantidad_prescrita, dosis, frecuencia, duracion) "
        "VALUES (%d, %d, %d, '%s', '%s', '%s')",
        det->folio, det->num_med, det->cantidad_prescrita, 
        dosis_safe, frecuencia_safe, duracion_safe);
    
    // Ejecuta
    if (mysql_query(conexion, query) == 0) {
        resultado = 1;
        printf("[SERVIDOR] Detalle receta creado para folio: %d\n", det->folio);
    } else {
        fprintf(stderr, "[SERVIDOR] Error: %s\n", mysql_error(conexion));
    }
    
    // Envía
    write(fd_cliente, &resultado, sizeof(int));
}

// Lee todos los detalles de una receta específica
void leer_detalles_receta(int folio, int fd_cliente) {
    MYSQL_RES *resultado; // Resultados
    MYSQL_ROW fila;       // Fila
    int count = 0;        // Contador
    DetalleReceta det;    // Estructura temporal
    char query[500];      // Consulta
    
    // Construye SELECT para este folio
    sprintf(query, "SELECT * FROM DET_RECETA WHERE folio=%d", folio);
    
    // Ejecuta
    if (mysql_query(conexion, query)) {
        write(fd_cliente, &count, sizeof(int));
        return;
    }
    
    // Almacena
    resultado = mysql_store_result(conexion);
    count = mysql_num_rows(resultado);
    
    // Envía total
    write(fd_cliente, &count, sizeof(int));
    
    // Envía cada detalle
    while ((fila = mysql_fetch_row(resultado))) {
        det.id_detalle = atoi(fila[0]);           // ID del detalle
        det.folio = atoi(fila[1]);                // Folio de la receta
        det.num_med = atoi(fila[2]);              // Número de medicamento
        det.cantidad_prescrita = atoi(fila[3]);   // Cantidad prescrita
        strcpy(det.dosis, fila[4] ? fila[4] : "");           // Dosis
        strcpy(det.frecuencia, fila[5] ? fila[5] : "");      // Frecuencia
        strcpy(det.duracion, fila[6] ? fila[6] : "");        // Duración
        
        write(fd_cliente, &det, sizeof(DetalleReceta));
    }
    
    // Libera
    mysql_free_result(resultado);
    printf("[SERVIDOR] Enviados %d detalles de receta\n", count);
}

// Elimina un detalle de receta
void eliminar_detalle_receta(int id_detalle, int fd_cliente) {
    int resultado; // Resultado
    
    // Usa función genérica
    resultado = eliminar_registro(conexion, "DET_RECETA", "id_detalle", id_detalle);
    
    if (resultado) {
        printf("[SERVIDOR] Detalle receta eliminado: %d\n", id_detalle);
    }
    
    // Envía
    write(fd_cliente, &resultado, sizeof(int));
}

// ========== PROCESADOR PRINCIPAL DE MENSAJES ==========

// Función central que recibe mensajes del cliente y los procesa
void procesar_mensaje(Mensaje *msg, int fd_cliente) {
    // Procesa mensajes de PACIENTE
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
    // Procesa mensajes de TELEFONO
    else if (strcmp(msg->entidad, "TELEFONO") == 0) {
        if (strcmp(msg->operacion, "CREATE") == 0)
            crear_telefono(&msg->datos.telefono, fd_cliente);
        else if (strcmp(msg->operacion, "READ") == 0)
            leer_telefonos(msg->id, fd_cliente);
        else if (strcmp(msg->operacion, "DELETE") == 0)
            eliminar_telefono(msg->id, fd_cliente);
    }
    // Procesa mensajes de MEDICO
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
    // Procesa mensajes de PACIENTE_MEDICO
    else if (strcmp(msg->entidad, "PACIENTE_MEDICO") == 0) {
        if (strcmp(msg->operacion, "CREATE") == 0)
            asignar_medico_paciente(&msg->datos.pac_med, fd_cliente);
        else if (strcmp(msg->operacion, "READ") == 0)
            leer_asignaciones(fd_cliente);
        else if (strcmp(msg->operacion, "DELETE") == 0)
            eliminar_asignacion(msg->id, fd_cliente);
    }
    // Procesa mensajes de MEDICAMENTO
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
    // Procesa mensajes de RECETA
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
    // Procesa mensajes de DET_RECETA
    else if (strcmp(msg->entidad, "DET_RECETA") == 0) {
        if (strcmp(msg->operacion, "CREATE") == 0)
            crear_detalle_receta(&msg->datos.detalle, fd_cliente);
        else if (strcmp(msg->operacion, "READ") == 0)
            leer_detalles_receta(msg->id, fd_cliente);
        else if (strcmp(msg->operacion, "DELETE") == 0)
            eliminar_detalle_receta(msg->id, fd_cliente);
    }
    // Procesa mensaje de salida
    else if (strcmp(msg->operacion, "EXIT") == 0) {
        int resultado = 1; // Confirma desconexión
        write(fd_cliente, &resultado, sizeof(int));
        printf("[SERVIDOR] Cliente desconectado\n");
    }
}

// ========== FUNCIÓN MAIN ==========

int main() {
    int fd_servidor, fd_cliente; // Descriptores de archivo para FIFOs
    Mensaje msg;                 // Estructura para recibir mensajes
    
    // Banner de inicio
    printf("╔════════════════════════════════════╗\n");
    printf("║  SERVIDOR HOSPITAL - Iniciando...  ║\n");
    printf("╚════════════════════════════════════╝\n\n");
    
    // Intenta conectar a MySQL
    if (!conectar_db()) {
        printf("[SERVIDOR] No se pudo conectar a MySQL\n");
        return 1; // Termina con código de error
    }
    
    // Inicializa los FIFOs
    inicializar_servidor();
    printf("[SERVIDOR] Esperando conexiones...\n\n");
    
    // Bucle infinito del servidor
    while (1) {
        // Abre FIFO servidor en modo lectura (bloquea hasta que cliente conecte)
        fd_servidor = open(FIFO_SERVER, O_RDONLY);
        if (fd_servidor == -1) continue; // Si falla, reintenta
        
        // Abre FIFO cliente en modo escritura
        fd_cliente = open(FIFO_CLIENT, O_WRONLY);
        if (fd_cliente == -1) {
            close(fd_servidor); // Cierra el otro FIFO
            continue;           // Reintenta
        }
        
        // Bucle de procesamiento de mensajes del cliente actual
        while (read(fd_servidor, &msg, sizeof(Mensaje)) > 0) {
            // Procesa el mensaje recibido
            procesar_mensaje(&msg, fd_cliente);
            
            // Si el cliente envió EXIT, sale del bucle
            if (strcmp(msg.operacion, "EXIT") == 0) break;
        }
        
        // Cierra los FIFOs para este cliente
        close(fd_servidor);
        close(fd_cliente);
        // El bucle while(1) vuelve a esperar otro cliente
    }
    
    // Esta parte nunca se ejecuta (bucle infinito), pero es buena práctica
    mysql_close(conexion); // Cierra conexión MySQL
    limpiar_fifos();       // Elimina FIFOs
    return 0;              // Código de salida exitoso
}