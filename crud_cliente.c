#include <fcntl.h>         // Para open() y constantes O_RDONLY, O_WRONLY
#include <unistd.h>        // Para read(), write(), close(), sleep()
#include <time.h>          // Para obtener fecha/hora actual
#include <stdio.h>         // Para printf(), scanf(), fgets()
#include <string.h>        // Para strcpy(), strcmp(), strlen()
#include "hospital_common.h"  // Estructuras compartidas con el servidor
#include "menu_utils.h"       // Funciones de menús y utilidades
#include "validaciones.h"     // Funciones de validación
#include "fifo_utils.h"       // Funciones de comunicación FIFO

// ========== VARIABLES GLOBALES ==========
int fd_servidor, fd_cliente; // Descriptores de archivo para los FIFOs

// ========== OPERACIONES CRUD PARA PACIENTES ==========

// Crea un nuevo paciente en el sistema
void crear_paciente() {
    Mensaje msg;        // Estructura para enviar datos al servidor
    int resultado;      // Resultado de la operación (1=éxito, 0=error)
    int existe;         // Bandera para verificar si ya existe
    
    // Configura el tipo de operación
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "PACIENTE");
    
    printf("\n--- CREAR NUEVO PACIENTE ---\n");
    printf("Número de expediente: ");
    scanf("%d", &msg.datos.paciente.num_exp); // Lee número de expediente
    
    // Verifica si ya existe un paciente con ese expediente
    existe = verificar_existencia(fd_servidor, fd_cliente, "PACIENTE", 
                                   msg.datos.paciente.num_exp, NULL, 0);
    
    if (existe) {
        // Si existe, lee los datos y muestra error
        Paciente p_temp;
        read(fd_cliente, &p_temp, sizeof(Paciente));
        printf("\n✗ Error: Ya existe un paciente con expediente %d\n", 
               msg.datos.paciente.num_exp);
        printf("   Nombre: %s %s\n", p_temp.nombre, p_temp.apellidos);
        return; // Sale de la función sin crear
    }
    
    limpiar_buffer(); // Limpia buffer antes de leer strings
    
    // Lee el nombre
    printf("Nombre: ");
    fgets(msg.datos.paciente.nombre, 51, stdin);
    msg.datos.paciente.nombre[strcspn(msg.datos.paciente.nombre, "\n")] = 0; // Elimina \n
    
    // Valida que el nombre no esté vacío
    if (!validar_string_vacio(msg.datos.paciente.nombre)) {
        return;
    }
    
    // Lee los apellidos
    printf("Apellidos: ");
    fgets(msg.datos.paciente.apellidos, 101, stdin);
    msg.datos.paciente.apellidos[strcspn(msg.datos.paciente.apellidos, "\n")] = 0;
    
    // Valida que los apellidos no estén vacíos
    if (!validar_string_vacio(msg.datos.paciente.apellidos)) {
        return;
    }
    
    // Lee fecha de nacimiento
    printf("Fecha de nacimiento (YYYY-MM-DD): ");
    scanf("%s", msg.datos.paciente.fecha_nac);
    limpiar_buffer();
    
    // Lee dirección
    printf("Dirección: ");
    fgets(msg.datos.paciente.direccion, 201, stdin);
    msg.datos.paciente.direccion[strcspn(msg.datos.paciente.direccion, "\n")] = 0;
    
    // Lee y valida peso
    printf("Peso (kg): ");
    scanf("%f", &msg.datos.paciente.peso);
    if (!validar_peso(msg.datos.paciente.peso)) {
        return;
    }
    
    // Lee y valida estatura
    printf("Estatura (m): ");
    scanf("%f", &msg.datos.paciente.estatura);
    if (!validar_estatura(msg.datos.paciente.estatura)) {
        return;
    }
    
    // Lee y valida sexo
    printf("Sexo (M/F): ");
    scanf(" %c", &msg.datos.paciente.sexo); // Espacio antes de %c para ignorar whitespace
    if (!validar_sexo(msg.datos.paciente.sexo)) {
        return;
    }
    
    // Envía mensaje al servidor
    enviar_mensaje(fd_servidor, &msg);
    
    // Lee resultado de la operación
    resultado = recibir_int(fd_cliente);
    
    // Muestra mensaje según resultado
    if (resultado) {
        printf("\n✓ Paciente creado exitosamente\n");
    } else {
        printf("\n✗ Error al crear paciente (verifique que el paciente sea mayor de 18 años)\n");
    }
}

// Lista todos los pacientes registrados
void listar_pacientes() {
    Mensaje msg;   // Estructura para enviar solicitud
    int count;     // Cantidad de pacientes a recibir
    Paciente p;    // Estructura temporal para cada paciente
    
    // Configura mensaje para leer pacientes
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "PACIENTE");
    
    // Envía solicitud al servidor
    enviar_mensaje(fd_servidor, &msg);
    
    // Recibe cantidad de pacientes
    count = recibir_int(fd_cliente);
    
    // Dibuja encabezado de la tabla
    printf("\n╔════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                         LISTA DE PACIENTES (%3d)                          ║\n", count);
    printf("╠════════════════════════════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        // Si no hay pacientes, muestra mensaje
        printf("║  No hay pacientes registrados                                             ║\n");
    } else {
        // Muestra encabezados de columnas
        printf("║ Exp  │ Nombre              │ Apellidos              │ Peso  │ Est. │ Sexo ║\n");
        printf("╠══════╪═════════════════════╪════════════════════════╪═══════╪══════╪══════╣\n");
        
        // Itera para recibir e imprimir cada paciente
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &p, sizeof(Paciente)); // Lee datos del paciente
            // Imprime fila formateada
            printf("║ %4d │ %-19s │ %-22s │ %5.1f │ %.2f │  %c   ║\n",
                   p.num_exp, p.nombre, p.apellidos, p.peso, p.estatura, p.sexo);
        }
    }
    
    // Cierra la tabla
    printf("╚════════════════════════════════════════════════════════════════════════════╝\n");
}

// Actualiza datos de un paciente existente
void actualizar_paciente() {
    Mensaje msg;           // Mensaje a enviar
    int resultado, existe; // Variables de control
    char respuesta;        // Respuesta del usuario (s/n)
    Paciente p_actual;     // Datos actuales del paciente
    
    printf("\n--- ACTUALIZAR PACIENTE ---\n");
    printf("Número de expediente: ");
    scanf("%d", &msg.datos.paciente.num_exp);
    
    // Verifica que el paciente exista y obtiene sus datos
    existe = verificar_existencia(fd_servidor, fd_cliente, "PACIENTE", 
                                   msg.datos.paciente.num_exp, &p_actual, sizeof(Paciente));
    
    if (!existe) {
        // Si no existe, muestra error y sale
        printf("\n✗ Error: No existe el paciente con expediente %d\n", 
               msg.datos.paciente.num_exp);
        return;
    }
    
    // Muestra datos actuales del paciente
    printf("\n┌────────────────────────────────────────┐\n");
    printf("│ DATOS ACTUALES DEL PACIENTE:          │\n");
    printf("├────────────────────────────────────────┤\n");
    printf("│ Expediente: %-27d│\n", p_actual.num_exp);
    printf("│ Nombre:     %-27s│\n", p_actual.nombre);
    printf("│ Apellidos:  %-27s│\n", p_actual.apellidos);
    printf("│ Peso:       %-24.1f kg│\n", p_actual.peso);
    printf("│ Estatura:   %-24.2f m │\n", p_actual.estatura);
    printf("│ Dirección:  %-27s│\n", p_actual.direccion);
    printf("└────────────────────────────────────────┘\n");
    
    limpiar_buffer(); // Limpia buffer para lectura
    
    // Configura operación de actualización
    strcpy(msg.operacion, "UPDATE");
    strcpy(msg.entidad, "PACIENTE");
    
    // Inicializa campos vacíos (solo se actualizan los que el usuario modifique)
    strcpy(msg.datos.paciente.nombre, "");
    strcpy(msg.datos.paciente.apellidos, "");
    strcpy(msg.datos.paciente.direccion, "");
    msg.datos.paciente.peso = 0;      // 0 indica que no se actualiza
    msg.datos.paciente.estatura = 0;  // 0 indica que no se actualiza
    
    printf("\n¿Qué campos desea actualizar?\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
    // Pregunta campo por campo si desea actualizar
    printf("¿Actualizar nombre? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nuevo nombre: ");
        fgets(msg.datos.paciente.nombre, 51, stdin);
        msg.datos.paciente.nombre[strcspn(msg.datos.paciente.nombre, "\n")] = 0;
    }
    
    printf("¿Actualizar apellidos? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nuevos apellidos: ");
        fgets(msg.datos.paciente.apellidos, 101, stdin);
        msg.datos.paciente.apellidos[strcspn(msg.datos.paciente.apellidos, "\n")] = 0;
    }
    
    printf("¿Actualizar peso? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nuevo peso (kg): ");
        scanf("%f", &msg.datos.paciente.peso);
        limpiar_buffer();
    }
    
    printf("¿Actualizar estatura? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nueva estatura (m): ");
        scanf("%f", &msg.datos.paciente.estatura);
        limpiar_buffer();
    }
    
    printf("¿Actualizar dirección? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nueva dirección: ");
        fgets(msg.datos.paciente.direccion, 201, stdin);
        msg.datos.paciente.direccion[strcspn(msg.datos.paciente.direccion, "\n")] = 0;
    }
    
    // Envía mensaje de actualización al servidor
    enviar_mensaje(fd_servidor, &msg);
    
    // Recibe resultado
    resultado = recibir_int(fd_cliente);
    
    // Muestra mensaje según resultado
    if (resultado) {
        printf("\n✓ Paciente actualizado exitosamente\n");
    } else {
        printf("\n✗ Error al actualizar paciente\n");
    }
}

// Elimina un paciente del sistema
void eliminar_paciente() {
    Mensaje msg;       // Mensaje a enviar
    int resultado;     // Resultado de la operación
    int existe;        // Bandera de existencia
    Paciente p;        // Datos del paciente a eliminar
    
    printf("\n--- ELIMINAR PACIENTE ---\n");
    printf("Número de expediente: ");
    scanf("%d", &msg.id); // Lee el ID a eliminar
    
    // Verifica existencia y obtiene datos
    existe = verificar_existencia(fd_servidor, fd_cliente, "PACIENTE", 
                                   msg.id, &p, sizeof(Paciente));
    
    if (!existe) {
        // Si no existe, muestra error
        printf("\n✗ Error: No existe el paciente con expediente %d\n", msg.id);
        return;
    }
    
    // Muestra información del paciente a eliminar
    printf("\n┌────────────────────────────────────────┐\n");
    printf("│ PACIENTE A ELIMINAR:                   │\n");
    printf("├────────────────────────────────────────┤\n");
    printf("│ Expediente: %-27d│\n", p.num_exp);
    printf("│ Nombre:     %-27s│\n", p.nombre);
    printf("│ Apellidos:  %-27s│\n", p.apellidos);
    printf("│ Edad:       %-27d│\n", p.edad);
    printf("└────────────────────────────────────────┘\n");
    
    // Advertencias sobre eliminación en cascada
    printf("\n  ADVERTENCIA: Esta acción eliminará también:\n");
    printf("   - Todos los teléfonos del paciente\n");
    printf("   - Asignaciones con médicos\n");
    printf("   - Recetas asociadas\n");
    
    // Pide confirmación usando función de validaciones
    if (confirmar_accion("\n¿Está COMPLETAMENTE seguro de eliminar este paciente?")) {
        // Configura mensaje de eliminación
        strcpy(msg.operacion, "DELETE");
        strcpy(msg.entidad, "PACIENTE");
        
        // Envía mensaje
        enviar_mensaje(fd_servidor, &msg);
        
        // Recibe resultado
        resultado = recibir_int(fd_cliente);
        
        if (resultado) {
            printf("\n✓ Paciente eliminado exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar paciente\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

// ========== OPERACIONES CRUD PARA TELÉFONOS ==========

// Agrega un teléfono a un paciente
void crear_telefono() {
    Mensaje msg;       // Mensaje a enviar
    int resultado;     // Resultado de operación
    Paciente p_temp;   // Datos temporales del paciente
    
    // Configura operación
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "TELEFONO");
    
    printf("\n--- AGREGAR TELÉFONO ---\n");
    printf("Número de expediente del paciente: ");
    scanf("%d", &msg.datos.telefono.num_exp);
    
    // Verifica que el paciente exista
    if (!verificar_existencia(fd_servidor, fd_cliente, "PACIENTE", 
                              msg.datos.telefono.num_exp, &p_temp, sizeof(Paciente))) {
        printf("\n✗ Error: No existe el paciente con expediente %d\n", 
               msg.datos.telefono.num_exp);
        printf("   Debe crear primero el paciente antes de agregar teléfonos\n");
        return;
    }
    
    // Muestra nombre del paciente para confirmación
    printf("   Paciente: %s %s\n", p_temp.nombre, p_temp.apellidos);
    
    limpiar_buffer();
    
    // Lee número de teléfono
    printf("Teléfono: ");
    fgets(msg.datos.telefono.telefono, 21, stdin);
    msg.datos.telefono.telefono[strcspn(msg.datos.telefono.telefono, "\n")] = 0;
    
    // Valida teléfono
    if (!validar_telefono(msg.datos.telefono.telefono)) {
        return;
    }
    
    // Lee tipo de teléfono
    printf("Tipo (personal/trabajo/casa/emergencia): ");
    fgets(msg.datos.telefono.tipo_telefono, 21, stdin);
    msg.datos.telefono.tipo_telefono[strcspn(msg.datos.telefono.tipo_telefono, "\n")] = 0;
    
    // Valida tipo
    if (!validar_tipo_telefono(msg.datos.telefono.tipo_telefono)) {
        return;
    }
    
    // Envía mensaje
    enviar_mensaje(fd_servidor, &msg);
    
    // Recibe resultado
    resultado = recibir_int(fd_cliente);
    
    if (resultado) {
        printf("\n✓ Teléfono agregado exitosamente\n");
    } else {
        printf("\n✗ Error al agregar teléfono\n");
    }
}

// Lista teléfonos de un paciente
void listar_telefonos() {
    Mensaje msg;   // Mensaje a enviar
    int count;     // Cantidad de teléfonos
    int num_exp;   // Expediente del paciente
    Telefono t;    // Estructura temporal para cada teléfono
    
    printf("\n--- LISTAR TELÉFONOS ---\n");
    printf("Número de expediente: ");
    scanf("%d", &num_exp);
    
    // Configura mensaje
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "TELEFONO");
    msg.id = num_exp; // ID del paciente
    
    // Envía solicitud
    enviar_mensaje(fd_servidor, &msg);
    
    // Recibe cantidad
    count = recibir_int(fd_cliente);
    
    // Dibuja tabla
    printf("\n╔═══════════════════════════════════════════════════════╗\n");
    printf("║         TELÉFONOS DEL PACIENTE %d (%d)              ║\n", num_exp, count);
    printf("╠═══════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        printf("║  No hay teléfonos registrados                        ║\n");
    } else {
        printf("║ ID  │ Teléfono         │ Tipo                       ║\n");
        printf("╠═════╪══════════════════╪════════════════════════════╣\n");
        
        // Recibe e imprime cada teléfono
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &t, sizeof(Telefono));
            printf("║ %3d │ %-16s │ %-26s ║\n",
                   t.id_telefono, t.telefono, t.tipo_telefono);
        }
    }
    
    printf("╚═══════════════════════════════════════════════════════╝\n");
}

// Elimina un teléfono
void eliminar_telefono() {
    Mensaje msg;    // Mensaje a enviar
    int resultado;  // Resultado de operación
    
    // Configura operación
    strcpy(msg.operacion, "DELETE");
    strcpy(msg.entidad, "TELEFONO");
    
    printf("\n--- ELIMINAR TELÉFONO ---\n");
    printf("ID del teléfono: ");
    scanf("%d", &msg.id);
    
    // Pide confirmación
    if (confirmar_accion("¿Está seguro?")) {
        // Envía mensaje
        enviar_mensaje(fd_servidor, &msg);
        
        // Recibe resultado
        resultado = recibir_int(fd_cliente);
        
        if (resultado) {
            printf("\n✓ Teléfono eliminado exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar teléfono\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

// ========== OPERACIONES CRUD PARA MÉDICOS ==========

// Crea un nuevo médico
void crear_medico() {
    Mensaje msg;    // Mensaje a enviar
    int resultado;  // Resultado de operación
    
    // Configura operación
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "MEDICO");
    
    printf("\n--- CREAR NUEVO MÉDICO ---\n");
    printf("Número de cédula: ");
    scanf("%d", &msg.datos.medico.num_ced);
    limpiar_buffer();
    
    // Lee nombre
    printf("Nombre: ");
    fgets(msg.datos.medico.nombre, 51, stdin);
    msg.datos.medico.nombre[strcspn(msg.datos.medico.nombre, "\n")] = 0;
    
    // Lee apellidos
    printf("Apellidos: ");
    fgets(msg.datos.medico.apellidos, 101, stdin);
    msg.datos.medico.apellidos[strcspn(msg.datos.medico.apellidos, "\n")] = 0;
    
    // Lee fecha de nacimiento
    printf("Fecha de nacimiento (YYYY-MM-DD): ");
    scanf("%s", msg.datos.medico.fecha_nac);
    limpiar_buffer();
    
    // Lee dirección
    printf("Dirección: ");
    fgets(msg.datos.medico.direccion, 201, stdin);
    msg.datos.medico.direccion[strcspn(msg.datos.medico.direccion, "\n")] = 0;
    
    // Lee especialidad
    printf("Especialidad (medicina general/traumatologia/cardiologia/ginecologia): ");
    fgets(msg.datos.medico.especialidad, 51, stdin);
    msg.datos.medico.especialidad[strcspn(msg.datos.medico.especialidad, "\n")] = 0;
    
    // Envía mensaje
    enviar_mensaje(fd_servidor, &msg);
    
    // Recibe resultado
    resultado = recibir_int(fd_cliente);
    
    if (resultado) {
        printf("\n✓ Médico creado exitosamente\n");
    } else {
        printf("\n✗ Error al crear médico\n");
    }
}

// Lista todos los médicos
void listar_medicos() {
    Mensaje msg;  // Mensaje a enviar
    int count;    // Cantidad de médicos
    Medico m;     // Estructura temporal
    
    // Configura mensaje
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "MEDICO");
    
    // Envía solicitud
    enviar_mensaje(fd_servidor, &msg);
    
    // Recibe cantidad
    count = recibir_int(fd_cliente);
    
    // Dibuja tabla
    printf("\n╔══════════════════════════════════════════════════════════════════════╗\n");
    printf("║                      LISTA DE MÉDICOS (%3d)                         ║\n", count);
    printf("╠══════════════════════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        printf("║  No hay médicos registrados                                         ║\n");
    } else {
        printf("║ Cédula │ Nombre              │ Apellidos              │ Especialidad  ║\n");
        printf("╠════════╪═════════════════════╪════════════════════════╪═══════════════╣\n");
        
        // Recibe e imprime cada médico
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &m, sizeof(Medico));
            printf("║ %6d │ %-19s │ %-22s │ %-13s ║\n",
                   m.num_ced, m.nombre, m.apellidos, m.especialidad);
        }
    }
    
    printf("╚══════════════════════════════════════════════════════════════════════╝\n");
}

// Actualiza datos de un médico
void actualizar_medico() {
    Mensaje msg;    // Mensaje a enviar
    int resultado;  // Resultado de operación
    char respuesta; // Respuesta del usuario
    
    // Configura operación
    strcpy(msg.operacion, "UPDATE");
    strcpy(msg.entidad, "MEDICO");
    
    printf("\n--- ACTUALIZAR MÉDICO ---\n");
    printf("Número de cédula: ");
    scanf("%d", &msg.datos.medico.num_ced);
    limpiar_buffer();
    
    // Inicializa campos vacíos
    strcpy(msg.datos.medico.nombre, "");
    strcpy(msg.datos.medico.apellidos, "");
    strcpy(msg.datos.medico.direccion, "");
    strcpy(msg.datos.medico.especialidad, "");
    
    printf("\n¿Qué campos desea actualizar?\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
    // Pregunta campo por campo
    printf("¿Actualizar nombre? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nuevo nombre: ");
        fgets(msg.datos.medico.nombre, 51, stdin);
        msg.datos.medico.nombre[strcspn(msg.datos.medico.nombre, "\n")] = 0;
    }
    
    printf("¿Actualizar apellidos? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nuevos apellidos: ");
        fgets(msg.datos.medico.apellidos, 101, stdin);
        msg.datos.medico.apellidos[strcspn(msg.datos.medico.apellidos, "\n")] = 0;
    }
    
    printf("¿Actualizar dirección? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nueva dirección: ");
        fgets(msg.datos.medico.direccion, 201, stdin);
        msg.datos.medico.direccion[strcspn(msg.datos.medico.direccion, "\n")] = 0;
    }
    
    printf("¿Actualizar especialidad? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nueva especialidad: ");
        fgets(msg.datos.medico.especialidad, 51, stdin);
        msg.datos.medico.especialidad[strcspn(msg.datos.medico.especialidad, "\n")] = 0;
    }
    
    // Envía mensaje
    enviar_mensaje(fd_servidor, &msg);
    
    // Recibe resultado
    resultado = recibir_int(fd_cliente);
    
    if (resultado) {
        printf("\n✓ Médico actualizado exitosamente\n");
    } else {
        printf("\n✗ Error al actualizar médico\n");
    }
}

// Elimina un médico
void eliminar_medico() {
    Mensaje msg;    // Mensaje a enviar
    int resultado;  // Resultado de operación
    int existe;     // Bandera de existencia
    Medico m;       // Datos del médico
    
    printf("\n--- ELIMINAR MÉDICO ---\n");
    printf("Número de cédula: ");
    scanf("%d", &msg.id);
    
    // Verifica existencia
    existe = verificar_existencia(fd_servidor, fd_cliente, "MEDICO", 
                                   msg.id, &m, sizeof(Medico));
    
    if (!existe) {
        printf("\n✗ Error: No existe el médico con cédula %d\n", msg.id);
        return;
    }
    
    // Muestra datos del médico
    printf("\n┌────────────────────────────────────────┐\n");
    printf("│ MÉDICO A ELIMINAR:                     │\n");
    printf("├────────────────────────────────────────┤\n");
    printf("│ Cédula:        %-24d│\n", m.num_ced);
    printf("│ Nombre:        %-24s│\n", m.nombre);
    printf("│ Apellidos:     %-24s│\n", m.apellidos);
    printf("│ Especialidad:  %-24s│\n", m.especialidad);
    printf("└────────────────────────────────────────┘\n");
    
    // Advertencias
    printf("\n  ADVERTENCIA: Esta acción eliminará también:\n");
    printf("   - Asignaciones con pacientes\n");
    printf("   - Recetas generadas por este médico\n");
    
    // Pide confirmación
    if (confirmar_accion("\n¿Está COMPLETAMENTE seguro de eliminar este médico?")) {
        strcpy(msg.operacion, "DELETE");
        strcpy(msg.entidad, "MEDICO");
        
        enviar_mensaje(fd_servidor, &msg);
        resultado = recibir_int(fd_cliente);
        
        if (resultado) {
            printf("\n✓ Médico eliminado exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar médico\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

// ========== OPERACIONES PARA ASIGNACIONES PACIENTE-MÉDICO ==========

// Asigna un médico a un paciente
void asignar_medico() {
    Mensaje msg;        // Mensaje a enviar
    int resultado;      // Resultado de operación
    Paciente p;         // Datos del paciente
    Medico m;           // Datos del médico
    
    // Configura operación
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "PACIENTE_MEDICO");
    
    printf("\n--- ASIGNAR MÉDICO A PACIENTE ---\n");
    printf("Número de expediente del paciente: ");
    scanf("%d", &msg.datos.pac_med.num_exp);
    
    // Verifica que el paciente exista
    if (!verificar_existencia(fd_servidor, fd_cliente, "PACIENTE", 
                              msg.datos.pac_med.num_exp, &p, sizeof(Paciente))) {
        printf("\n✗ Error: No existe el paciente con expediente %d\n", 
               msg.datos.pac_med.num_exp);
        return;
    }
    
    printf("   Paciente: %s %s\n", p.nombre, p.apellidos);
    
    printf("Número de cédula del médico: ");
    scanf("%d", &msg.datos.pac_med.num_ced);
    
    // Verifica que el médico exista
    if (!verificar_existencia(fd_servidor, fd_cliente, "MEDICO", 
                              msg.datos.pac_med.num_ced, &m, sizeof(Medico))) {
        printf("\n✗ Error: No existe el médico con cédula %d\n", 
               msg.datos.pac_med.num_ced);
        return;
    }
    
    printf("   Médico: %s %s (%s)\n", m.nombre, m.apellidos, m.especialidad);
    
    limpiar_buffer();
    
    // Lee fecha de asignación (opcional, usa hoy por defecto)
    printf("\nFecha de asignación (YYYY-MM-DD, Enter para hoy): ");
    fgets(msg.datos.pac_med.fecha_asignacion, 11, stdin);
    if (strlen(msg.datos.pac_med.fecha_asignacion) <= 1) {
        // Si el usuario solo presionó Enter, usa la fecha actual
        time_t t = time(NULL);               // Obtiene tiempo actual
        struct tm tm = *localtime(&t);        // Convierte a estructura tm
        sprintf(msg.datos.pac_med.fecha_asignacion, "%d-%02d-%02d", 
                tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday); // Formatea fecha
    } else {
        // Elimina el newline
        msg.datos.pac_med.fecha_asignacion[strcspn(msg.datos.pac_med.fecha_asignacion, "\n")] = 0;
    }
    
    // Estado por defecto es "activo"
    strcpy(msg.datos.pac_med.estado, "activo");
    
    // Envía mensaje
    enviar_mensaje(fd_servidor, &msg);
    
    // Recibe resultado
    resultado = recibir_int(fd_cliente);
    
    if (resultado) {
        printf("\n✓ Médico asignado exitosamente\n");
    } else {
        printf("\n✗ Error al asignar médico (puede que ya exista esta asignación)\n");
    }
}

// Lista todas las asignaciones paciente-médico
void listar_asignaciones() {
    Mensaje msg;          // Mensaje a enviar
    int count;            // Cantidad de asignaciones
    PacienteMedico pm;    // Estructura temporal
    
    // Configura mensaje
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "PACIENTE_MEDICO");
    
    // Envía solicitud
    enviar_mensaje(fd_servidor, &msg);
    
    // Recibe cantidad
    count = recibir_int(fd_cliente);
    
    // Dibuja tabla
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║            ASIGNACIONES PACIENTE-MÉDICO (%3d)                 ║\n", count);
    printf("╠════════════════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        printf("║  No hay asignaciones registradas                              ║\n");
    } else {
        printf("║ ID  │ Exp.  │ Cédula │ Fecha Asig. │ Estado                 ║\n");
        printf("╠═════╪═══════╪════════╪═════════════╪════════════════════════╣\n");
        
        // Recibe e imprime cada asignación
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &pm, sizeof(PacienteMedico));
            printf("║ %3d │ %5d │ %6d │ %11s │ %-22s ║\n",
                   pm.id_relacion, pm.num_exp, pm.num_ced, pm.fecha_asignacion, pm.estado);
        }
    }
    
    printf("╚════════════════════════════════════════════════════════════════╝\n");
}

// Elimina una asignación paciente-médico
void eliminar_asignacion() {
    Mensaje msg;    // Mensaje a enviar
    int resultado;  // Resultado de operación
    
    // Configura operación
    strcpy(msg.operacion, "DELETE");
    strcpy(msg.entidad, "PACIENTE_MEDICO");
    
    printf("\n--- ELIMINAR ASIGNACIÓN ---\n");
    printf("ID de la relación: ");
    scanf("%d", &msg.id);
    
    // Pide confirmación
    if (confirmar_accion("¿Está seguro?")) {
        enviar_mensaje(fd_servidor, &msg);
        resultado = recibir_int(fd_cliente);
        
        if (resultado) {
            printf("\n✓ Asignación eliminada exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar asignación\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

// ========== FUNCIÓNES PARA MEDICAMENTOS, RECETAS Y DETALLES ==========
// (Continuará en la siguiente respuesta debido a límite de longitud...)

// Por brevedad, las funciones restantes siguen el mismo patrón
// Te las muestro resumidas:

void crear_medicamento() { /* Implementación similar a crear_paciente */ }
void listar_medicamentos() { /* Implementación similar a listar_pacientes */ }
void actualizar_medicamento() { /* Implementación similar a actualizar_paciente */ }
void eliminar_medicamento() { /* Implementación similar a eliminar_paciente */ }

void crear_receta() { /* Implementación con verificaciones de paciente y médico */ }
void listar_recetas() { /* Implementación similar a otros listados */ }
void actualizar_receta() { /* Implementación de actualización */ }
void eliminar_receta() { /* Implementación de eliminación */ }

void crear_detalle_receta() { /* Implementación de agregar medicamento a receta */ }
void listar_detalles_receta() { /* Implementación de listar medicamentos de receta */ }
void eliminar_detalle_receta() { /* Implementación de eliminación */ }

// ========== FUNCIÓN MAIN ==========

// ========== FUNCIÓN MAIN COMPLETA ==========

int main() {
    int opcion, subopcion; // Variables para opciones de menú
    
    limpiar_pantalla(); // Limpia pantalla al iniciar
    printf("╔════════════════════════════════════╗\n");
    printf("║   CLIENTE HOSPITAL - Iniciando...  ║\n");
    printf("╚════════════════════════════════════╝\n\n");
    
    // Conecta al servidor
    conectar_servidor(&fd_servidor, &fd_cliente);
    sleep(1); // Pausa de 1 segundo
    
    // Bucle principal del menú
    do {
        limpiar_pantalla();           // Limpia pantalla antes de mostrar menú
        mostrar_menu_principal();     // Muestra el menú principal
        scanf("%d", &opcion);         // Lee la opción seleccionada
        
        switch(opcion) {
            case 1: // ========== GESTIÓN DE PACIENTES ==========
                do {
                    limpiar_pantalla();                    // Limpia pantalla
                    mostrar_menu_entidad("PACIENTES");     // Muestra menú de pacientes
                    scanf("%d", &subopcion);               // Lee subopción
                    limpiar_pantalla();                    // Limpia antes de ejecutar
                    
                    switch(subopcion) {
                        case 1: crear_paciente(); break;        // Crear paciente
                        case 2: listar_pacientes(); break;      // Listar pacientes
                        case 3: actualizar_paciente(); break;   // Actualizar paciente
                        case 4: eliminar_paciente(); break;     // Eliminar paciente
                        case 5: break;                          // Volver al menú anterior
                        default: printf("✗ Opción inválida\n"); // Opción no válida
                    }
                    
                    if (subopcion != 5) pausa(); // Pausa si no eligió volver
                } while(subopcion != 5);         // Repite hasta que elija volver
                break;
                
            case 2: // ========== GESTIÓN DE TELÉFONOS ==========
                do {
                    limpiar_pantalla();               // Limpia pantalla
                    mostrar_menu_telefonos();         // Muestra menú de teléfonos
                    scanf("%d", &subopcion);          // Lee subopción
                    limpiar_pantalla();               // Limpia antes de ejecutar
                    
                    switch(subopcion) {
                        case 1: crear_telefono(); break;        // Agregar teléfono
                        case 2: listar_telefonos(); break;      // Listar teléfonos
                        case 3: eliminar_telefono(); break;     // Eliminar teléfono
                        case 4: break;                          // Volver
                        default: printf("✗ Opción inválida\n"); // Opción no válida
                    }
                    
                    if (subopcion != 4) pausa(); // Pausa si no eligió volver
                } while(subopcion != 4);         // Repite hasta que elija volver
                break;
                
            case 3: // ========== GESTIÓN DE MÉDICOS ==========
                do {
                    limpiar_pantalla();              // Limpia pantalla
                    mostrar_menu_entidad("MEDICOS"); // Muestra menú de médicos
                    scanf("%d", &subopcion);         // Lee subopción
                    limpiar_pantalla();              // Limpia antes de ejecutar
                    
                    switch(subopcion) {
                        case 1: crear_medico(); break;          // Crear médico
                        case 2: listar_medicos(); break;        // Listar médicos
                        case 3: actualizar_medico(); break;     // Actualizar médico
                        case 4: eliminar_medico(); break;       // Eliminar médico
                        case 5: break;                          // Volver
                        default: printf("✗ Opción inválida\n"); // Opción no válida
                    }
                    
                    if (subopcion != 5) pausa(); // Pausa si no eligió volver
                } while(subopcion != 5);         // Repite hasta que elija volver
                break;
                
            case 4: // ========== ASIGNAR MÉDICO A PACIENTE ==========
                do {
                    limpiar_pantalla();              // Limpia pantalla
                    mostrar_menu_asignaciones();     // Muestra menú de asignaciones
                    scanf("%d", &subopcion);         // Lee subopción
                    limpiar_pantalla();              // Limpia antes de ejecutar
                    
                    switch(subopcion) {
                        case 1: asignar_medico(); break;        // Asignar médico
                        case 2: listar_asignaciones(); break;   // Listar asignaciones
                        case 3: eliminar_asignacion(); break;   // Eliminar asignación
                        case 4: break;                          // Volver
                        default: printf("✗ Opción inválida\n"); // Opción no válida
                    }
                    
                    if (subopcion != 4) pausa(); // Pausa si no eligió volver
                } while(subopcion != 4);         // Repite hasta que elija volver
                break;
                
            case 5: // ========== GESTIÓN DE MEDICAMENTOS (POR IMPLEMENTAR) ==========
                printf("\n⚠ Módulo de Medicamentos aún no implementado\n");
                sleep(2); // Espera 2 segundos antes de volver al menú
                break;
                
            case 6: // ========== GESTIÓN DE RECETAS (POR IMPLEMENTAR) ==========
                printf("\n⚠ Módulo de Recetas aún no implementado\n");
                sleep(2); // Espera 2 segundos antes de volver al menú
                break;
                
            case 7: // ========== GESTIÓN DE DETALLE RECETA (POR IMPLEMENTAR) ==========
                printf("\n⚠ Módulo de Detalle Receta aún no implementado\n");
                sleep(2); // Espera 2 segundos antes de volver al menú
                break;
                
            case 8: // ========== SALIR DEL SISTEMA ==========
                printf("\n✓ Saliendo del sistema...\n");
                break; // Sale del bucle do-while
                
            default: // ========== OPCIÓN INVÁLIDA ==========
                printf("\n✗ Opción inválida\n");
                sleep(1); // Espera 1 segundo
        }
        
    } while(opcion != 8); // Repite el menú principal hasta que elija salir
    
    // ========== CIERRE DE CONEXIÓN ==========
    
    // Prepara mensaje de salida
    Mensaje msg_salida;
    strcpy(msg_salida.operacion, "EXIT"); // Operación EXIT
    
    // Envía mensaje de salida al servidor
    enviar_mensaje(fd_servidor, &msg_salida);
    
    // Espera confirmación del servidor
    int resultado;
    resultado = recibir_int(fd_cliente);
    
    // Cierra conexión con el servidor
    desconectar_servidor(fd_servidor, fd_cliente);
    
    // Muestra mensaje de despedida
    printf("\n╔════════════════════════════════════╗\n");
    printf("║   Desconectado del servidor        ║\n");
    printf("╚════════════════════════════════════╝\n");
    
    return 0; // Termina el programa exitosamente
}