#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>

#define FIFO_SERVER "/tmp/hospital_server"
#define FIFO_CLIENT "/tmp/hospital_client"

typedef struct {
    int num_exp;
    char nombre[51];
    char apellidos[101];
    char fecha_nac[11];
    int edad;
    char direccion[201];
    float peso;
    float estatura;
    char sexo;
} Paciente;

typedef struct {
    int id_telefono;
    int num_exp;
    char telefono[21];
    char tipo_telefono[21];
} Telefono;

typedef struct {
    int num_ced;
    char nombre[51];
    char apellidos[101];
    char fecha_nac[11];
    int edad;
    char direccion[201];
    char especialidad[51];
} Medico;

typedef struct {
    int id_relacion;
    int num_exp;
    int num_ced;
    char fecha_asignacion[11];
    char estado[21];
} PacienteMedico;

typedef struct {
    int num_med;
    char nombre[101];
    char descrip[501];
    char presentacion[51];
    char fecha_caducidad[11];
    int cantidad;
} Medicamento;

typedef struct {
    int folio;
    char fecha_receta[11];
    char lugar[101];
    int num_exp;
    int num_ced;
} Receta;

typedef struct {
    int id_detalle;
    int folio;
    int num_med;
    int cantidad_prescrita;
    char dosis[101];
    char frecuencia[51];
    char duracion[51];
} DetalleReceta;

typedef struct {
    char operacion[20];
    char entidad[30];
    int id;
    union {
        Paciente paciente;
        Telefono telefono;
        Medico medico;
        PacienteMedico pac_med;
        Medicamento medicamento;
        Receta receta;
        DetalleReceta detalle;
    } datos;
} Mensaje;

int fd_servidor, fd_cliente;

void limpiar_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void limpiar_pantalla() {
    system("clear || cls");
}

void conectar_servidor() {
    fd_servidor = open(FIFO_SERVER, O_WRONLY);
    if (fd_servidor == -1) {
        perror("[CLIENTE] Error: No se pudo conectar");
        printf("Asegúrate de que el servidor esté ejecutándose.\n");
        exit(1);
    }
    
    fd_cliente = open(FIFO_CLIENT, O_RDONLY);
    if (fd_cliente == -1) {
        perror("[CLIENTE] Error al abrir FIFO cliente");
        close(fd_servidor);
        exit(1);
    }
    
    printf("✓ Conectado al servidor exitosamente\n");
}

void desconectar_servidor() {
    close(fd_servidor);
    close(fd_cliente);
}

void mostrar_menu_principal() {
    printf("\n╔════════════════════════════════════╗\n");
    printf("║    SISTEMA HOSPITALARIO - MENU     ║\n");
    printf("╠════════════════════════════════════╣\n");
    printf("║ 1. Gestión de Pacientes            ║\n");
    printf("║ 2. Gestión de Teléfonos            ║\n");
    printf("║ 3. Gestión de Médicos              ║\n");
    printf("║ 4. Asignar Médico a Paciente       ║\n");
    printf("║ 5. Gestión de Medicamentos         ║\n");
    printf("║ 6. Gestión de Recetas              ║\n");
    printf("║ 7. Gestión de Detalle Receta       ║\n");
    printf("║ 8. Salir                           ║\n");
    printf("╚════════════════════════════════════╝\n");
    printf("Seleccione una opción: ");
}

void mostrar_menu_entidad(char* entidad) {
    printf("\n╔════════════════════════════════════╗\n");
    printf("║     GESTIÓN DE %-20s║\n", entidad);
    printf("╠════════════════════════════════════╣\n");
    printf("║ 1. Crear                           ║\n");
    printf("║ 2. Listar                          ║\n");
    printf("║ 3. Actualizar                      ║\n");
    printf("║ 4. Eliminar                        ║\n");
    printf("║ 5. Volver                          ║\n");
    printf("╚════════════════════════════════════╝\n");
    printf("Seleccione una opción: ");
}

void crear_paciente() {
    Mensaje msg;
    int resultado, existe;
    
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "PACIENTE");
    
    printf("\n--- CREAR NUEVO PACIENTE ---\n");
    printf("Número de expediente: ");
    scanf("%d", &msg.datos.paciente.num_exp);
    
    // Verificar si ya existe
    Mensaje msg_verify;
    strcpy(msg_verify.operacion, "VERIFY");
    strcpy(msg_verify.entidad, "PACIENTE");
    msg_verify.id = msg.datos.paciente.num_exp;
    
    write(fd_servidor, &msg_verify, sizeof(Mensaje));
    read(fd_cliente, &existe, sizeof(int));
    
    if (existe) {
        Paciente p_temp;
        read(fd_cliente, &p_temp, sizeof(Paciente));
        printf("\n✗ Error: Ya existe un paciente con expediente %d\n", msg.datos.paciente.num_exp);
        printf("   Nombre: %s %s\n", p_temp.nombre, p_temp.apellidos);
        return;
    }
    
    limpiar_buffer();
    
    printf("Nombre: ");
    fgets(msg.datos.paciente.nombre, 51, stdin);
    msg.datos.paciente.nombre[strcspn(msg.datos.paciente.nombre, "\n")] = 0;
    
    if (strlen(msg.datos.paciente.nombre) == 0) {
        printf("\n✗ Error: El nombre no puede estar vacío\n");
        return;
    }
    
    printf("Apellidos: ");
    fgets(msg.datos.paciente.apellidos, 101, stdin);
    msg.datos.paciente.apellidos[strcspn(msg.datos.paciente.apellidos, "\n")] = 0;
    
    if (strlen(msg.datos.paciente.apellidos) == 0) {
        printf("\n✗ Error: Los apellidos no pueden estar vacíos\n");
        return;
    }
    
    printf("Fecha de nacimiento (YYYY-MM-DD): ");
    scanf("%s", msg.datos.paciente.fecha_nac);
    limpiar_buffer();
    
    printf("Dirección: ");
    fgets(msg.datos.paciente.direccion, 201, stdin);
    msg.datos.paciente.direccion[strcspn(msg.datos.paciente.direccion, "\n")] = 0;
    
    printf("Peso (kg): ");
    scanf("%f", &msg.datos.paciente.peso);
    
    if (msg.datos.paciente.peso <= 0 || msg.datos.paciente.peso > 500) {
        printf("\n✗ Error: Peso inválido (debe estar entre 1 y 500 kg)\n");
        return;
    }
    
    printf("Estatura (m): ");
    scanf("%f", &msg.datos.paciente.estatura);
    
    if (msg.datos.paciente.estatura <= 0 || msg.datos.paciente.estatura > 3.0) {
        printf("\n✗ Error: Estatura inválida (debe estar entre 0.1 y 3.0 m)\n");
        return;
    }
    
    printf("Sexo (M/F): ");
    scanf(" %c", &msg.datos.paciente.sexo);
    
    if (msg.datos.paciente.sexo != 'M' && msg.datos.paciente.sexo != 'F') {
        printf("\n✗ Error: Sexo inválido (debe ser M o F)\n");
        return;
    }
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Paciente creado exitosamente\n");
    } else {
        printf("\n✗ Error al crear paciente (verifique que el paciente sea mayor de 18 años)\n");
    }
}

void listar_pacientes() {
    Mensaje msg;
    int count;
    Paciente p;
    
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "PACIENTE");
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &count, sizeof(int));
    
    printf("\n╔════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                         LISTA DE PACIENTES (%3d)                          ║\n", count);
    printf("╠════════════════════════════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        printf("║  No hay pacientes registrados                                             ║\n");
    } else {
        printf("║ Exp  │ Nombre              │ Apellidos              │ Peso  │ Est. │ Sexo ║\n");
        printf("╠══════╪═════════════════════╪════════════════════════╪═══════╪══════╪══════╣\n");
        
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &p, sizeof(Paciente));
            printf("║ %4d │ %-19s │ %-22s │ %5.1f │ %.2f │  %c   ║\n",
                   p.num_exp, p.nombre, p.apellidos, p.peso, p.estatura, p.sexo);
        }
    }
    
    printf("╚════════════════════════════════════════════════════════════════════════════╝\n");
}

void actualizar_paciente() {
    Mensaje msg, msg_verify;
    int resultado, existe;
    char respuesta;
    Paciente p_actual;
    
    printf("\n--- ACTUALIZAR PACIENTE ---\n");
    printf("Número de expediente: ");
    scanf("%d", &msg.datos.paciente.num_exp);
    
    // Verificar si existe el paciente
    strcpy(msg_verify.operacion, "VERIFY");
    strcpy(msg_verify.entidad, "PACIENTE");
    msg_verify.id = msg.datos.paciente.num_exp;
    
    write(fd_servidor, &msg_verify, sizeof(Mensaje));
    read(fd_cliente, &existe, sizeof(int));
    
    if (!existe) {
        printf("\n✗ Error: No existe el paciente con expediente %d\n", msg.datos.paciente.num_exp);
        return;
    }
    
    // Leer y mostrar datos actuales
    read(fd_cliente, &p_actual, sizeof(Paciente));
    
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
    
    limpiar_buffer();
    
    strcpy(msg.operacion, "UPDATE");
    strcpy(msg.entidad, "PACIENTE");
    
    // Inicializar con valores vacíos
    strcpy(msg.datos.paciente.nombre, "");
    strcpy(msg.datos.paciente.apellidos, "");
    strcpy(msg.datos.paciente.direccion, "");
    msg.datos.paciente.peso = 0;
    msg.datos.paciente.estatura = 0;
    
    printf("\n¿Qué campos desea actualizar?\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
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
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Paciente actualizado exitosamente\n");
    } else {
        printf("\n✗ Error al actualizar paciente\n");
    }
}

void eliminar_paciente() {
    Mensaje msg;
    int resultado, existe;
    char confirmacion;
    Paciente p;
    
    printf("\n--- ELIMINAR PACIENTE ---\n");
    printf("Número de expediente: ");
    scanf("%d", &msg.id);
    
    // Verificar si existe
    strcpy(msg.operacion, "VERIFY");
    strcpy(msg.entidad, "PACIENTE");
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &existe, sizeof(int));
    
    if (!existe) {
        printf("\n✗ Error: No existe el paciente con expediente %d\n", msg.id);
        return;
    }
    
    // Leer datos del paciente
    read(fd_cliente, &p, sizeof(Paciente));
    
    printf("\n┌────────────────────────────────────────┐\n");
    printf("│ PACIENTE A ELIMINAR:                   │\n");
    printf("├────────────────────────────────────────┤\n");
    printf("│ Expediente: %-27d│\n", p.num_exp);
    printf("│ Nombre:     %-27s│\n", p.nombre);
    printf("│ Apellidos:  %-27s│\n", p.apellidos);
    printf("│ Edad:       %-27d│\n", p.edad);
    printf("└────────────────────────────────────────┘\n");
    
    printf("\n⚠️  ADVERTENCIA: Esta acción eliminará también:\n");
    printf("   - Todos los teléfonos del paciente\n");
    printf("   - Asignaciones con médicos\n");
    printf("   - Recetas asociadas\n");
    
    printf("\n¿Está COMPLETAMENTE seguro de eliminar este paciente? (s/n): ");
    limpiar_buffer();
    scanf("%c", &confirmacion);
    
    if (confirmacion == 's' || confirmacion == 'S') {
        strcpy(msg.operacion, "DELETE");
        write(fd_servidor, &msg, sizeof(Mensaje));
        read(fd_cliente, &resultado, sizeof(int));
        
        if (resultado) {
            printf("\n✓ Paciente eliminado exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar paciente\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

void crear_telefono() {
    Mensaje msg;
    int resultado, existe;
    
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "TELEFONO");
    
    printf("\n--- AGREGAR TELÉFONO ---\n");
    printf("Número de expediente del paciente: ");
    scanf("%d", &msg.datos.telefono.num_exp);
    
    // Verificar que el paciente exista
    Mensaje msg_verify;
    strcpy(msg_verify.operacion, "VERIFY");
    strcpy(msg_verify.entidad, "PACIENTE");
    msg_verify.id = msg.datos.telefono.num_exp;
    
    write(fd_servidor, &msg_verify, sizeof(Mensaje));
    read(fd_cliente, &existe, sizeof(int));
    
    if (!existe) {
        printf("\n✗ Error: No existe el paciente con expediente %d\n", msg.datos.telefono.num_exp);
        printf("   Debe crear primero el paciente antes de agregar teléfonos\n");
        return;
    }
    
    Paciente p_temp;
    read(fd_cliente, &p_temp, sizeof(Paciente));
    printf("   Paciente: %s %s\n", p_temp.nombre, p_temp.apellidos);
    
    limpiar_buffer();
    
    printf("Teléfono: ");
    fgets(msg.datos.telefono.telefono, 21, stdin);
    msg.datos.telefono.telefono[strcspn(msg.datos.telefono.telefono, "\n")] = 0;
    
    if (strlen(msg.datos.telefono.telefono) < 7) {
        printf("\n✗ Error: Teléfono inválido (mínimo 7 dígitos)\n");
        return;
    }
    
    printf("Tipo (personal/trabajo/casa/emergencia): ");
    fgets(msg.datos.telefono.tipo_telefono, 21, stdin);
    msg.datos.telefono.tipo_telefono[strcspn(msg.datos.telefono.tipo_telefono, "\n")] = 0;
    
    // Validar tipo de teléfono
    if (strcmp(msg.datos.telefono.tipo_telefono, "personal") != 0 &&
        strcmp(msg.datos.telefono.tipo_telefono, "trabajo") != 0 &&
        strcmp(msg.datos.telefono.tipo_telefono, "casa") != 0 &&
        strcmp(msg.datos.telefono.tipo_telefono, "emergencia") != 0) {
        printf("\n✗ Error: Tipo de teléfono inválido\n");
        printf("   Tipos válidos: personal, trabajo, casa, emergencia\n");
        return;
    }
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Teléfono agregado exitosamente\n");
    } else {
        printf("\n✗ Error al agregar teléfono\n");
    }
}

void listar_telefonos() {
    Mensaje msg;
    int count, num_exp;
    Telefono t;
    
    printf("\n--- LISTAR TELÉFONOS ---\n");
    printf("Número de expediente: ");
    scanf("%d", &num_exp);
    
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "TELEFONO");
    msg.id = num_exp;
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &count, sizeof(int));
    
    printf("\n╔═══════════════════════════════════════════════════════╗\n");
    printf("║         TELÉFONOS DEL PACIENTE %d (%d)              ║\n", num_exp, count);
    printf("╠═══════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        printf("║  No hay teléfonos registrados                        ║\n");
    } else {
        printf("║ ID  │ Teléfono         │ Tipo                       ║\n");
        printf("╠═════╪══════════════════╪════════════════════════════╣\n");
        
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &t, sizeof(Telefono));
            printf("║ %3d │ %-16s │ %-26s ║\n",
                   t.id_telefono, t.telefono, t.tipo_telefono);
        }
    }
    
    printf("╚═══════════════════════════════════════════════════════╝\n");
}

void eliminar_telefono() {
    Mensaje msg;
    int resultado;
    char confirmacion;
    
    strcpy(msg.operacion, "DELETE");
    strcpy(msg.entidad, "TELEFONO");
    
    printf("\n--- ELIMINAR TELÉFONO ---\n");
    printf("ID del teléfono: ");
    scanf("%d", &msg.id);
    
    printf("¿Está seguro? (s/n): ");
    limpiar_buffer();
    scanf("%c", &confirmacion);
    
    if (confirmacion == 's' || confirmacion == 'S') {
        write(fd_servidor, &msg, sizeof(Mensaje));
        read(fd_cliente, &resultado, sizeof(int));
        
        if (resultado) {
            printf("\n✓ Teléfono eliminado exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar teléfono\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

void crear_medico() {
    Mensaje msg;
    int resultado;
    
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "MEDICO");
    
    printf("\n--- CREAR NUEVO MÉDICO ---\n");
    printf("Número de cédula: ");
    scanf("%d", &msg.datos.medico.num_ced);
    limpiar_buffer();
    
    printf("Nombre: ");
    fgets(msg.datos.medico.nombre, 51, stdin);
    msg.datos.medico.nombre[strcspn(msg.datos.medico.nombre, "\n")] = 0;
    
    printf("Apellidos: ");
    fgets(msg.datos.medico.apellidos, 101, stdin);
    msg.datos.medico.apellidos[strcspn(msg.datos.medico.apellidos, "\n")] = 0;
    
    printf("Fecha de nacimiento (YYYY-MM-DD): ");
    scanf("%s", msg.datos.medico.fecha_nac);
    limpiar_buffer();
    
    printf("Dirección: ");
    fgets(msg.datos.medico.direccion, 201, stdin);
    msg.datos.medico.direccion[strcspn(msg.datos.medico.direccion, "\n")] = 0;
    
    printf("Especialidad (medicina general/traumatologia/cardiologia/ginecologia): ");
    fgets(msg.datos.medico.especialidad, 51, stdin);
    msg.datos.medico.especialidad[strcspn(msg.datos.medico.especialidad, "\n")] = 0;
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Médico creado exitosamente\n");
    } else {
        printf("\n✗ Error al crear médico\n");
    }
}

void listar_medicos() {
    Mensaje msg;
    int count;
    Medico m;
    
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "MEDICO");
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &count, sizeof(int));
    
    printf("\n╔══════════════════════════════════════════════════════════════════════╗\n");
    printf("║                      LISTA DE MÉDICOS (%3d)                         ║\n", count);
    printf("╠══════════════════════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        printf("║  No hay médicos registrados                                         ║\n");
    } else {
        printf("║ Cédula │ Nombre              │ Apellidos              │ Especialidad  ║\n");
        printf("╠════════╪═════════════════════╪════════════════════════╪═══════════════╣\n");
        
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &m, sizeof(Medico));
            printf("║ %6d │ %-19s │ %-22s │ %-13s ║\n",
                   m.num_ced, m.nombre, m.apellidos, m.especialidad);
        }
    }
    
    printf("╚══════════════════════════════════════════════════════════════════════╝\n");
}

void actualizar_medico() {
    Mensaje msg;
    int resultado;
    char respuesta;
    
    strcpy(msg.operacion, "UPDATE");
    strcpy(msg.entidad, "MEDICO");
    
    printf("\n--- ACTUALIZAR MÉDICO ---\n");
    printf("Número de cédula: ");
    scanf("%d", &msg.datos.medico.num_ced);
    limpiar_buffer();
    
    // Inicializar con valores vacíos
    strcpy(msg.datos.medico.nombre, "");
    strcpy(msg.datos.medico.apellidos, "");
    strcpy(msg.datos.medico.direccion, "");
    strcpy(msg.datos.medico.especialidad, "");
    
    printf("\n¿Qué campos desea actualizar?\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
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
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Médico actualizado exitosamente\n");
    } else {
        printf("\n✗ Error al actualizar médico\n");
    }
}

void eliminar_medico() {
    Mensaje msg;
    int resultado, existe;
    char confirmacion;
    Medico m;
    
    printf("\n--- ELIMINAR MÉDICO ---\n");
    printf("Número de cédula: ");
    scanf("%d", &msg.id);
    
    // Verificar si existe
    strcpy(msg.operacion, "VERIFY");
    strcpy(msg.entidad, "MEDICO");
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &existe, sizeof(int));
    
    if (!existe) {
        printf("\n✗ Error: No existe el médico con cédula %d\n", msg.id);
        return;
    }
    
    // Leer datos del médico
    read(fd_cliente, &m, sizeof(Medico));
    
    printf("\n┌────────────────────────────────────────┐\n");
    printf("│ MÉDICO A ELIMINAR:                     │\n");
    printf("├────────────────────────────────────────┤\n");
    printf("│ Cédula:        %-24d│\n", m.num_ced);
    printf("│ Nombre:        %-24s│\n", m.nombre);
    printf("│ Apellidos:     %-24s│\n", m.apellidos);
    printf("│ Especialidad:  %-24s│\n", m.especialidad);
    printf("└────────────────────────────────────────┘\n");
    
    printf("\n⚠️  ADVERTENCIA: Esta acción eliminará también:\n");
    printf("   - Asignaciones con pacientes\n");
    printf("   - Recetas generadas por este médico\n");
    
    printf("\n¿Está COMPLETAMENTE seguro de eliminar este médico? (s/n): ");
    limpiar_buffer();
    scanf("%c", &confirmacion);
    
    if (confirmacion == 's' || confirmacion == 'S') {
        strcpy(msg.operacion, "DELETE");
        write(fd_servidor, &msg, sizeof(Mensaje));
        read(fd_cliente, &resultado, sizeof(int));
        
        if (resultado) {
            printf("\n✓ Médico eliminado exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar médico\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

void asignar_medico() {
    Mensaje msg;
    int resultado, existe_pac, existe_med;
    Paciente p;
    Medico m;
    
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "PACIENTE_MEDICO");
    
    printf("\n--- ASIGNAR MÉDICO A PACIENTE ---\n");
    printf("Número de expediente del paciente: ");
    scanf("%d", &msg.datos.pac_med.num_exp);
    
    // Verificar que el paciente exista
    Mensaje msg_verify;
    strcpy(msg_verify.operacion, "VERIFY");
    strcpy(msg_verify.entidad, "PACIENTE");
    msg_verify.id = msg.datos.pac_med.num_exp;
    
    write(fd_servidor, &msg_verify, sizeof(Mensaje));
    read(fd_cliente, &existe_pac, sizeof(int));
    
    if (!existe_pac) {
        printf("\n✗ Error: No existe el paciente con expediente %d\n", msg.datos.pac_med.num_exp);
        return;
    }
    
    read(fd_cliente, &p, sizeof(Paciente));
    printf("   Paciente: %s %s\n", p.nombre, p.apellidos);
    
    printf("Número de cédula del médico: ");
    scanf("%d", &msg.datos.pac_med.num_ced);
    
    // Verificar que el médico exista
    strcpy(msg_verify.operacion, "VERIFY");
    strcpy(msg_verify.entidad, "MEDICO");
    msg_verify.id = msg.datos.pac_med.num_ced;
    
    write(fd_servidor, &msg_verify, sizeof(Mensaje));
    read(fd_cliente, &existe_med, sizeof(int));
    
    if (!existe_med) {
        printf("\n✗ Error: No existe el médico con cédula %d\n", msg.datos.pac_med.num_ced);
        return;
    }
    
    read(fd_cliente, &m, sizeof(Medico));
    printf("   Médico: %s %s (%s)\n", m.nombre, m.apellidos, m.especialidad);
    
    limpiar_buffer();
    
    printf("\nFecha de asignación (YYYY-MM-DD, Enter para hoy): ");
    fgets(msg.datos.pac_med.fecha_asignacion, 11, stdin);
    if (strlen(msg.datos.pac_med.fecha_asignacion) <= 1) {
        time_t t = time(NULL);
        struct tm tm = *localtime(&t);
        sprintf(msg.datos.pac_med.fecha_asignacion, "%d-%02d-%02d", 
                tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    } else {
        msg.datos.pac_med.fecha_asignacion[strcspn(msg.datos.pac_med.fecha_asignacion, "\n")] = 0;
    }
    
    strcpy(msg.datos.pac_med.estado, "activo");
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Médico asignado exitosamente\n");
    } else {
        printf("\n✗ Error al asignar médico (puede que ya exista esta asignación)\n");
    }
}

void listar_asignaciones() {
    Mensaje msg;
    int count;
    PacienteMedico pm;
    
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "PACIENTE_MEDICO");
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &count, sizeof(int));
    
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║            ASIGNACIONES PACIENTE-MÉDICO (%3d)                 ║\n", count);
    printf("╠════════════════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        printf("║  No hay asignaciones registradas                              ║\n");
    } else {
        printf("║ ID  │ Exp.  │ Cédula │ Fecha Asig. │ Estado                 ║\n");
        printf("╠═════╪═══════╪════════╪═════════════╪════════════════════════╣\n");
        
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &pm, sizeof(PacienteMedico));
            printf("║ %3d │ %5d │ %6d │ %11s │ %-22s ║\n",
                   pm.id_relacion, pm.num_exp, pm.num_ced, pm.fecha_asignacion, pm.estado);
        }
    }
    
    printf("╚════════════════════════════════════════════════════════════════╝\n");
}

void eliminar_asignacion() {
    Mensaje msg;
    int resultado;
    char confirmacion;
    
    strcpy(msg.operacion, "DELETE");
    strcpy(msg.entidad, "PACIENTE_MEDICO");
    
    printf("\n--- ELIMINAR ASIGNACIÓN ---\n");
    printf("ID de la relación: ");
    scanf("%d", &msg.id);
    
    printf("¿Está seguro? (s/n): ");
    limpiar_buffer();
    scanf("%c", &confirmacion);
    
    if (confirmacion == 's' || confirmacion == 'S') {
        write(fd_servidor, &msg, sizeof(Mensaje));
        read(fd_cliente, &resultado, sizeof(int));
        
        if (resultado) {
            printf("\n✓ Asignación eliminada exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar asignación\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

void crear_medicamento() {
    Mensaje msg;
    int resultado;
    
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "MEDICAMENTO");
    
    printf("\n--- CREAR NUEVO MEDICAMENTO ---\n");
    printf("Número de medicamento: ");
    scanf("%d", &msg.datos.medicamento.num_med);
    limpiar_buffer();
    
    printf("Nombre: ");
    fgets(msg.datos.medicamento.nombre, 101, stdin);
    msg.datos.medicamento.nombre[strcspn(msg.datos.medicamento.nombre, "\n")] = 0;
    
    printf("Descripción: ");
    fgets(msg.datos.medicamento.descrip, 501, stdin);
    msg.datos.medicamento.descrip[strcspn(msg.datos.medicamento.descrip, "\n")] = 0;
    
    printf("Presentación: ");
    fgets(msg.datos.medicamento.presentacion, 51, stdin);
    msg.datos.medicamento.presentacion[strcspn(msg.datos.medicamento.presentacion, "\n")] = 0;
    
    printf("Fecha de caducidad (YYYY-MM-DD): ");
    scanf("%s", msg.datos.medicamento.fecha_caducidad);
    
    printf("Cantidad: ");
    scanf("%d", &msg.datos.medicamento.cantidad);
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Medicamento creado exitosamente\n");
    } else {
        printf("\n✗ Error al crear medicamento\n");
    }
}

void listar_medicamentos() {
    Mensaje msg;
    int count;
    Medicamento med;
    
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "MEDICAMENTO");
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &count, sizeof(int));
    
    printf("\n╔═══════════════════════════════════════════════════════════════════════╗\n");
    printf("║                   LISTA DE MEDICAMENTOS (%3d)                        ║\n", count);
    printf("╠═══════════════════════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        printf("║  No hay medicamentos registrados                                     ║\n");
    } else {
        printf("║ Num  │ Nombre                   │ Presentación  │ Caducidad  │ Cant. ║\n");
        printf("╠══════╪══════════════════════════╪═══════════════╪════════════╪═══════╣\n");
        
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &med, sizeof(Medicamento));
            printf("║ %4d │ %-24s │ %-13s │ %10s │ %5d ║\n",
                   med.num_med, med.nombre, med.presentacion, 
                   med.fecha_caducidad, med.cantidad);
        }
    }
    
    printf("╚═══════════════════════════════════════════════════════════════════════╝\n");
}

void actualizar_medicamento() {
    Mensaje msg;
    int resultado;
    char respuesta;
    
    strcpy(msg.operacion, "UPDATE");
    strcpy(msg.entidad, "MEDICAMENTO");
    
    printf("\n--- ACTUALIZAR MEDICAMENTO ---\n");
    printf("Número de medicamento: ");
    scanf("%d", &msg.datos.medicamento.num_med);
    limpiar_buffer();
    
    // Inicializar con valores vacíos
    strcpy(msg.datos.medicamento.nombre, "");
    strcpy(msg.datos.medicamento.descrip, "");
    strcpy(msg.datos.medicamento.presentacion, "");
    msg.datos.medicamento.cantidad = -1; // -1 indica que no se actualiza
    
    printf("\n¿Qué campos desea actualizar?\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
    printf("¿Actualizar nombre? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nuevo nombre: ");
        fgets(msg.datos.medicamento.nombre, 101, stdin);
        msg.datos.medicamento.nombre[strcspn(msg.datos.medicamento.nombre, "\n")] = 0;
    }
    
    printf("¿Actualizar descripción? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nueva descripción: ");
        fgets(msg.datos.medicamento.descrip, 501, stdin);
        msg.datos.medicamento.descrip[strcspn(msg.datos.medicamento.descrip, "\n")] = 0;
    }
    
    printf("¿Actualizar presentación? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nueva presentación: ");
        fgets(msg.datos.medicamento.presentacion, 51, stdin);
        msg.datos.medicamento.presentacion[strcspn(msg.datos.medicamento.presentacion, "\n")] = 0;
    }
    
    printf("¿Actualizar cantidad? (s/n): ");
    scanf("%c", &respuesta);
    limpiar_buffer();
    if (respuesta == 's' || respuesta == 'S') {
        printf("Nueva cantidad: ");
        scanf("%d", &msg.datos.medicamento.cantidad);
        limpiar_buffer();
    }
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Medicamento actualizado exitosamente\n");
    } else {
        printf("\n✗ Error al actualizar medicamento\n");
    }
}

void eliminar_medicamento() {
    Mensaje msg;
    int resultado, existe;
    char confirmacion;
    Medicamento med;
    
    printf("\n--- ELIMINAR MEDICAMENTO ---\n");
    printf("Número de medicamento: ");
    scanf("%d", &msg.id);
    
    // Verificar si existe
    strcpy(msg.operacion, "VERIFY");
    strcpy(msg.entidad, "MEDICAMENTO");
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &existe, sizeof(int));
    
    if (!existe) {
        printf("\n✗ Error: No existe el medicamento con número %d\n", msg.id);
        return;
    }
    
    // Leer datos del medicamento
    read(fd_cliente, &med, sizeof(Medicamento));
    
    printf("\n┌────────────────────────────────────────────┐\n");
    printf("│ MEDICAMENTO A ELIMINAR:                    │\n");
    printf("├────────────────────────────────────────────┤\n");
    printf("│ Número:        %-28d│\n", med.num_med);
    printf("│ Nombre:        %-28s│\n", med.nombre);
    printf("│ Presentación:  %-28s│\n", med.presentacion);
    printf("│ Cantidad:      %-28d│\n", med.cantidad);
    printf("└────────────────────────────────────────────┘\n");
    
    printf("\n⚠️  ADVERTENCIA: Esta acción eliminará el medicamento\n");
    printf("   del inventario y de todas las recetas que lo contengan.\n");
    
    printf("\n¿Está seguro de eliminar este medicamento? (s/n): ");
    limpiar_buffer();
    scanf("%c", &confirmacion);
    
    if (confirmacion == 's' || confirmacion == 'S') {
        strcpy(msg.operacion, "DELETE");
        write(fd_servidor, &msg, sizeof(Mensaje));
        read(fd_cliente, &resultado, sizeof(int));
        
        if (resultado) {
            printf("\n✓ Medicamento eliminado exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar medicamento\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

void crear_receta() {
    Mensaje msg;
    int resultado, existe_pac, existe_med;
    Paciente p;
    Medico m;
    
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "RECETA");
    
    printf("\n--- CREAR NUEVA RECETA ---\n");
    printf("Folio: ");
    scanf("%d", &msg.datos.receta.folio);
    
    // Verificar si el folio ya existe
    Mensaje msg_verify;
    strcpy(msg_verify.operacion, "VERIFY");
    strcpy(msg_verify.entidad, "RECETA");
    msg_verify.id = msg.datos.receta.folio;
    
    write(fd_servidor, &msg_verify, sizeof(Mensaje));
    int existe_folio;
    read(fd_cliente, &existe_folio, sizeof(int));
    
    if (existe_folio) {
        Receta r_temp;
        read(fd_cliente, &r_temp, sizeof(Receta));
        printf("\n✗ Error: Ya existe una receta con el folio %d\n", msg.datos.receta.folio);
        return;
    }
    
    limpiar_buffer();
    
    printf("Fecha (YYYY-MM-DD, Enter para hoy): ");
    fgets(msg.datos.receta.fecha_receta, 11, stdin);
    if (strlen(msg.datos.receta.fecha_receta) <= 1) {
        time_t t = time(NULL);
        struct tm tm = *localtime(&t);
        sprintf(msg.datos.receta.fecha_receta, "%d-%02d-%02d", 
                tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    } else {
        msg.datos.receta.fecha_receta[strcspn(msg.datos.receta.fecha_receta, "\n")] = 0;
    }
    
    printf("Lugar (Enter para Tapachula, Chiapas): ");
    fgets(msg.datos.receta.lugar, 101, stdin);
    if (strlen(msg.datos.receta.lugar) <= 1) {
        strcpy(msg.datos.receta.lugar, "Tapachula, Chiapas");
    } else {
        msg.datos.receta.lugar[strcspn(msg.datos.receta.lugar, "\n")] = 0;
    }
    
    printf("Número de expediente del paciente: ");
    scanf("%d", &msg.datos.receta.num_exp);
    
    // Verificar que el paciente exista
    strcpy(msg_verify.operacion, "VERIFY");
    strcpy(msg_verify.entidad, "PACIENTE");
    msg_verify.id = msg.datos.receta.num_exp;
    
    write(fd_servidor, &msg_verify, sizeof(Mensaje));
    read(fd_cliente, &existe_pac, sizeof(int));
    
    if (!existe_pac) {
        printf("\n✗ Error: No existe el paciente con expediente %d\n", msg.datos.receta.num_exp);
        return;
    }
    
    read(fd_cliente, &p, sizeof(Paciente));
    printf("   Paciente: %s %s\n", p.nombre, p.apellidos);
    
    printf("Número de cédula del médico: ");
    scanf("%d", &msg.datos.receta.num_ced);
    
    // Verificar que el médico exista
    strcpy(msg_verify.operacion, "VERIFY");
    strcpy(msg_verify.entidad, "MEDICO");
    msg_verify.id = msg.datos.receta.num_ced;
    
    write(fd_servidor, &msg_verify, sizeof(Mensaje));
    read(fd_cliente, &existe_med, sizeof(int));
    
    if (!existe_med) {
        printf("\n✗ Error: No existe el médico con cédula %d\n", msg.datos.receta.num_ced);
        return;
    }
    
    read(fd_cliente, &m, sizeof(Medico));
    printf("   Médico: %s %s (%s)\n", m.nombre, m.apellidos, m.especialidad);
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Receta creada exitosamente\n");
    } else {
        printf("\n✗ Error al crear receta\n");
    }
}

void listar_recetas() {
    Mensaje msg;
    int count;
    Receta r;
    
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "RECETA");
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &count, sizeof(int));
    
    printf("\n╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║                      LISTA DE RECETAS (%3d)                       ║\n", count);
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        printf("║  No hay recetas registradas                                       ║\n");
    } else {
        printf("║ Folio │ Fecha      │ Lugar                │ Exp. │ Cédula       ║\n");
        printf("╠═══════╪════════════╪══════════════════════╪══════╪══════════════╣\n");
        
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &r, sizeof(Receta));
            printf("║ %5d │ %10s │ %-20s │ %4d │ %6d       ║\n",
                   r.folio, r.fecha_receta, r.lugar, r.num_exp, r.num_ced);
        }
    }
    
    printf("╚════════════════════════════════════════════════════════════════════╝\n");
}

void actualizar_receta() {
    Mensaje msg;
    int resultado;
    
    strcpy(msg.operacion, "UPDATE");
    strcpy(msg.entidad, "RECETA");
    
    printf("\n--- ACTUALIZAR RECETA ---\n");
    printf("Folio de la receta: ");
    scanf("%d", &msg.datos.receta.folio);
    limpiar_buffer();
    
    printf("Nuevo lugar: ");
    fgets(msg.datos.receta.lugar, 101, stdin);
    msg.datos.receta.lugar[strcspn(msg.datos.receta.lugar, "\n")] = 0;
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Receta actualizada exitosamente\n");
    } else {
        printf("\n✗ Error al actualizar receta\n");
    }
}

void eliminar_receta() {
    Mensaje msg;
    int resultado;
    char confirmacion;
    
    strcpy(msg.operacion, "DELETE");
    strcpy(msg.entidad, "RECETA");
    
    printf("\n--- ELIMINAR RECETA ---\n");
    printf("Folio de la receta: ");
    scanf("%d", &msg.id);
    
    printf("¿Está seguro? (s/n): ");
    limpiar_buffer();
    scanf("%c", &confirmacion);
    
    if (confirmacion == 's' || confirmacion == 'S') {
        write(fd_servidor, &msg, sizeof(Mensaje));
        read(fd_cliente, &resultado, sizeof(int));
        
        if (resultado) {
            printf("\n✓ Receta eliminada exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar receta\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

void crear_detalle_receta() {
    Mensaje msg;
    int resultado;
    
    strcpy(msg.operacion, "CREATE");
    strcpy(msg.entidad, "DET_RECETA");
    
    printf("\n--- AGREGAR MEDICAMENTO A RECETA ---\n");
    printf("Folio de la receta: ");
    scanf("%d", &msg.datos.detalle.folio);
    
    printf("Número de medicamento: ");
    scanf("%d", &msg.datos.detalle.num_med);
    
    printf("Cantidad prescrita: ");
    scanf("%d", &msg.datos.detalle.cantidad_prescrita);
    limpiar_buffer();
    
    printf("Dosis: ");
    fgets(msg.datos.detalle.dosis, 101, stdin);
    msg.datos.detalle.dosis[strcspn(msg.datos.detalle.dosis, "\n")] = 0;
    
    printf("Frecuencia (ej: cada 8 horas): ");
    fgets(msg.datos.detalle.frecuencia, 51, stdin);
    msg.datos.detalle.frecuencia[strcspn(msg.datos.detalle.frecuencia, "\n")] = 0;
    
    printf("Duración (ej: 7 días): ");
    fgets(msg.datos.detalle.duracion, 51, stdin);
    msg.datos.detalle.duracion[strcspn(msg.datos.detalle.duracion, "\n")] = 0;
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &resultado, sizeof(int));
    
    if (resultado) {
        printf("\n✓ Medicamento agregado a la receta exitosamente\n");
    } else {
        printf("\n✗ Error al agregar medicamento (verifique que existan el folio y medicamento)\n");
    }
}

void listar_detalles_receta() {
    Mensaje msg;
    int count, folio;
    DetalleReceta det;
    
    printf("\n--- DETALLE DE RECETA ---\n");
    printf("Folio de la receta: ");
    scanf("%d", &folio);
    
    strcpy(msg.operacion, "READ");
    strcpy(msg.entidad, "DET_RECETA");
    msg.id = folio;
    
    write(fd_servidor, &msg, sizeof(Mensaje));
    read(fd_cliente, &count, sizeof(int));
    
    printf("\n╔════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                    MEDICAMENTOS DE LA RECETA %d (%d)                      ║\n", folio, count);
    printf("╠════════════════════════════════════════════════════════════════════════════╣\n");
    
    if (count == 0) {
        printf("║  No hay medicamentos en esta receta                                       ║\n");
    } else {
        printf("║ ID  │ Med │ Cant │ Dosis            │ Frecuencia        │ Duración      ║\n");
        printf("╠═════╪═════╪══════╪══════════════════╪═══════════════════╪═══════════════╣\n");
        
        for (int i = 0; i < count; i++) {
            read(fd_cliente, &det, sizeof(DetalleReceta));
            printf("║ %3d │ %3d │ %4d │ %-16s │ %-17s │ %-13s ║\n",
                   det.id_detalle, det.num_med, det.cantidad_prescrita,
                   det.dosis, det.frecuencia, det.duracion);
        }
    }
    
    printf("╚════════════════════════════════════════════════════════════════════════════╝\n");
}

void eliminar_detalle_receta() {
    Mensaje msg;
    int resultado;
    char confirmacion;
    
    strcpy(msg.operacion, "DELETE");
    strcpy(msg.entidad, "DET_RECETA");
    
    printf("\n--- ELIMINAR MEDICAMENTO DE RECETA ---\n");
    printf("ID del detalle: ");
    scanf("%d", &msg.id);
    
    printf("¿Está seguro? (s/n): ");
    limpiar_buffer();
    scanf("%c", &confirmacion);
    
    if (confirmacion == 's' || confirmacion == 'S') {
        write(fd_servidor, &msg, sizeof(Mensaje));
        read(fd_cliente, &resultado, sizeof(int));
        
        if (resultado) {
            printf("\n✓ Medicamento eliminado de la receta exitosamente\n");
        } else {
            printf("\n✗ Error al eliminar medicamento\n");
        }
    } else {
        printf("\n✗ Operación cancelada\n");
    }
}

int main() {
    int opcion, subopcion;
    
    limpiar_pantalla();
    printf("╔════════════════════════════════════╗\n");
    printf("║   CLIENTE HOSPITAL - Iniciando...  ║\n");
    printf("╚════════════════════════════════════╝\n\n");
    
    conectar_servidor();
    sleep(1);
    
    do {
        limpiar_pantalla();
        mostrar_menu_principal();
        scanf("%d", &opcion);
        
        switch(opcion) {
            case 1: // Pacientes
                do {
                    limpiar_pantalla();
                    mostrar_menu_entidad("PACIENTES");
                    scanf("%d", &subopcion);
                    limpiar_pantalla();
                    
                    switch(subopcion) {
                        case 1: crear_paciente(); break;
                        case 2: listar_pacientes(); break;
                        case 3: actualizar_paciente(); break;
                        case 4: eliminar_paciente(); break;
                        case 5: break;
                        default: printf("✗ Opción inválida\n");
                    }
                    
                    if (subopcion != 5) {
                        printf("\nPresiona Enter para continuar...");
                        limpiar_buffer();
                        getchar();
                    }
                } while(subopcion != 5);
                break;
                
            case 2: // Teléfonos
                do {
                    limpiar_pantalla();
                    printf("\n╔════════════════════════════════════╗\n");
                    printf("║     GESTIÓN DE TELÉFONOS           ║\n");
                    printf("╠════════════════════════════════════╣\n");
                    printf("║ 1. Agregar teléfono                ║\n");
                    printf("║ 2. Listar teléfonos                ║\n");
                    printf("║ 3. Eliminar teléfono               ║\n");
                    printf("║ 4. Volver                          ║\n");
                    printf("╚════════════════════════════════════╝\n");
                    printf("Seleccione una opción: ");
                    scanf("%d", &subopcion);
                    limpiar_pantalla();
                    
                    switch(subopcion) {
                        case 1: crear_telefono(); break;
                        case 2: listar_telefonos(); break;
                        case 3: eliminar_telefono(); break;
                        case 4: break;
                        default: printf("✗ Opción inválida\n");
                    }
                    
                    if (subopcion != 4) {
                        printf("\nPresiona Enter para continuar...");
                        limpiar_buffer();
                        getchar();
                    }
                } while(subopcion != 4);
                break;
                
            case 3: // Médicos
                do {
                    limpiar_pantalla();
                    mostrar_menu_entidad("MEDICOS");
                    scanf("%d", &subopcion);
                    limpiar_pantalla();
                    
                    switch(subopcion) {
                        case 1: crear_medico(); break;
                        case 2: listar_medicos(); break;
                        case 3: actualizar_medico(); break;
                        case 4: eliminar_medico(); break;
                        case 5: break;
                        default: printf("✗ Opción inválida\n");
                    }
                    
                    if (subopcion != 5) {
                        printf("\nPresiona Enter para continuar...");
                        limpiar_buffer();
                        getchar();
                    }
                } while(subopcion != 5);
                break;
                
            case 4: // Asignaciones Paciente-Médico
                do {
                    limpiar_pantalla();
                    printf("\n╔════════════════════════════════════╗\n");
                    printf("║  ASIGNAR MÉDICO A PACIENTE         ║\n");
                    printf("╠════════════════════════════════════╣\n");
                    printf("║ 1. Asignar médico                  ║\n");
                    printf("║ 2. Listar asignaciones             ║\n");
                    printf("║ 3. Eliminar asignación             ║\n");
                    printf("║ 4. Volver                          ║\n");
                    printf("╚════════════════════════════════════╝\n");
                    printf("Seleccione una opción: ");
                    scanf("%d", &subopcion);
                    limpiar_pantalla();
                    
                    switch(subopcion) {
                        case 1: asignar_medico(); break;
                        case 2: listar_asignaciones(); break;
                        case 3: eliminar_asignacion(); break;
                        case 4: break;
                        default: printf("✗ Opción inválida\n");
                    }
                    
                    if (subopcion != 4) {
                        printf("\nPresiona Enter para continuar...");
                        limpiar_buffer();
                        getchar();
                    }
                } while(subopcion != 4);
                break;
                
            case 5: // Medicamentos
                do {
                    limpiar_pantalla();
                    mostrar_menu_entidad("MEDICAMENTOS");
                    scanf("%d", &subopcion);
                    limpiar_pantalla();
                    
                    switch(subopcion) {
                        case 1: crear_medicamento(); break;
                        case 2: listar_medicamentos(); break;
                        case 3: actualizar_medicamento(); break;
                        case 4: eliminar_medicamento(); break;
                        case 5: break;
                        default: printf("✗ Opción inválida\n");
                    }
                    
                    if (subopcion != 5) {
                        printf("\nPresiona Enter para continuar...");
                        limpiar_buffer();
                        getchar();
                    }
                } while(subopcion != 5);
                break;
                
            case 6: // Recetas
                do {
                    limpiar_pantalla();
                    mostrar_menu_entidad("RECETAS");
                    scanf("%d", &subopcion);
                    limpiar_pantalla();
                    
                    switch(subopcion) {
                        case 1: crear_receta(); break;
                        case 2: listar_recetas(); break;
                        case 3: actualizar_receta(); break;
                        case 4: eliminar_receta(); break;
                        case 5: break;
                        default: printf("✗ Opción inválida\n");
                    }
                    
                    if (subopcion != 5) {
                        printf("\nPresiona Enter para continuar...");
                        limpiar_buffer();
                        getchar();
                    }
                } while(subopcion != 5);
                break;
                
            case 7: // Detalle Receta
                do {
                    limpiar_pantalla();
                    printf("\n╔════════════════════════════════════╗\n");
                    printf("║     DETALLE DE RECETAS             ║\n");
                    printf("╠════════════════════════════════════╣\n");
                    printf("║ 1. Agregar medicamento             ║\n");
                    printf("║ 2. Ver detalle de receta           ║\n");
                    printf("║ 3. Eliminar medicamento            ║\n");
                    printf("║ 4. Volver                          ║\n");
                    printf("╚════════════════════════════════════╝\n");
                    printf("Seleccione una opción: ");
                    scanf("%d", &subopcion);
                    limpiar_pantalla();
                    
                    switch(subopcion) {
                        case 1: crear_detalle_receta(); break;
                        case 2: listar_detalles_receta(); break;
                        case 3: eliminar_detalle_receta(); break;
                        case 4: break;
                        default: printf("✗ Opción inválida\n");
                    }
                    
                    if (subopcion != 4) {
                        printf("\nPresiona Enter para continuar...");
                        limpiar_buffer();
                        getchar();
                    }
                } while(subopcion != 4);
                break;
                
            case 8:
                printf("\n✓ Saliendo del sistema...\n");
                break;
                
            default:
                printf("\n✗ Opción inválida\n");
                sleep(1);
        }
        
    } while(opcion != 8);
    
    Mensaje msg_salida;
    strcpy(msg_salida.operacion, "EXIT");
    write(fd_servidor, &msg_salida, sizeof(Mensaje));
    
    int resultado;
    read(fd_cliente, &resultado, sizeof(int));
    
    desconectar_servidor();
    
    printf("\n╔════════════════════════════════════╗\n");
    printf("║   Desconectado del servidor        ║\n");
    printf("╚════════════════════════════════════╝\n");
    
    return 0;
}