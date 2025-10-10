#ifndef MENU_UTILS_H
#define MENU_UTILS_H

// Funciones para manejo de buffers y pantalla
void limpiar_buffer();           // Limpia el buffer de entrada
void limpiar_pantalla();          // Limpia la pantalla de la terminal
void pausa();                     // Pausa y espera Enter del usuario

// Funciones para mostrar menús
void mostrar_menu_principal();    // Muestra el menú principal del sistema
void mostrar_menu_entidad(char* entidad); // Muestra menú CRUD genérico
void mostrar_menu_telefonos();    // Menú específico para teléfonos
void mostrar_menu_asignaciones(); // Menú específico para asignaciones
void mostrar_menu_detalle_receta(); // Menú específico para detalles de receta

#endif