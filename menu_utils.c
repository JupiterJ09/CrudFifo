#include <stdio.h>
#include <stdlib.h>
#include "menu_utils.h"

// Limpia el buffer de entrada estándar (elimina caracteres residuales)
void limpiar_buffer() {
    int c; // Variable temporal para almacenar caracteres
    // Lee y descarta caracteres hasta encontrar newline o EOF
    while ((c = getchar()) != '\n' && c != EOF);
}

// Limpia la pantalla de la terminal usando comando del sistema
void limpiar_pantalla() {
    system("clear"); // En Linux/Mac usa "clear", en Windows sería "cls"
}

// Pausa la ejecución y espera que el usuario presione Enter
void pausa() {
    printf("\nPresiona Enter para continuar..."); // Mensaje al usuario
    limpiar_buffer();  // Limpia buffer por si hay caracteres residuales
    getchar();         // Espera que el usuario presione Enter
}

// Muestra el menú principal del sistema hospitalario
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

// Muestra menú CRUD genérico para cualquier entidad
void mostrar_menu_entidad(char* entidad) {
    printf("\n╔════════════════════════════════════╗\n");
    printf("║     GESTIÓN DE %-20s║\n", entidad); // Formato dinámico
    printf("╠════════════════════════════════════╣\n");
    printf("║ 1. Crear                           ║\n");
    printf("║ 2. Listar                          ║\n");
    printf("║ 3. Actualizar                      ║\n");
    printf("║ 4. Eliminar                        ║\n");
    printf("║ 5. Volver                          ║\n");
    printf("╚════════════════════════════════════╝\n");
    printf("Seleccione una opción: ");
}

// Menú específico para gestión de teléfonos
void mostrar_menu_telefonos() {
    printf("\n╔════════════════════════════════════╗\n");
    printf("║     GESTIÓN DE TELÉFONOS           ║\n");
    printf("╠════════════════════════════════════╣\n");
    printf("║ 1. Agregar teléfono                ║\n");
    printf("║ 2. Listar teléfonos                ║\n");
    printf("║ 3. Eliminar teléfono               ║\n");
    printf("║ 4. Volver                          ║\n");
    printf("╚════════════════════════════════════╝\n");
    printf("Seleccione una opción: ");
}

// Menú para asignaciones paciente-médico
void mostrar_menu_asignaciones() {
    printf("\n╔════════════════════════════════════╗\n");
    printf("║  ASIGNAR MÉDICO A PACIENTE         ║\n");
    printf("╠════════════════════════════════════╣\n");
    printf("║ 1. Asignar médico                  ║\n");
    printf("║ 2. Listar asignaciones             ║\n");
    printf("║ 3. Eliminar asignación             ║\n");
    printf("║ 4. Volver                          ║\n");
    printf("╚════════════════════════════════════╝\n");
    printf("Seleccione una opción: ");
}

// Menú para detalle de recetas
void mostrar_menu_detalle_receta() {
    printf("\n╔════════════════════════════════════╗\n");
    printf("║     DETALLE DE RECETAS             ║\n");
    printf("╠════════════════════════════════════╣\n");
    printf("║ 1. Agregar medicamento             ║\n");
    printf("║ 2. Ver detalle de receta           ║\n");
    printf("║ 3. Eliminar medicamento            ║\n");
    printf("║ 4. Volver                          ║\n");
    printf("╚════════════════════════════════════╝\n");
    printf("Seleccione una opción: ");
}