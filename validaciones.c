#include <stdio.h>
#include <string.h>
#include "validaciones.h"
#include "menu_utils.h"

// Valida que el peso esté en un rango aceptable
int validar_peso(float peso) {
    // El peso debe estar entre 1 y 500 kg
    if (peso <= 0 || peso > 500) {
        printf("\n✗ Error: Peso inválido (debe estar entre 1 y 500 kg)\n");
        return 0; // Retorna 0 (falso) si es inválido
    }
    return 1; // Retorna 1 (verdadero) si es válido
}

// Valida que la estatura esté en un rango aceptable
int validar_estatura(float estatura) {
    // La estatura debe estar entre 0.1 y 3.0 metros
    if (estatura <= 0 || estatura > 3.0) {
        printf("\n✗ Error: Estatura inválida (debe estar entre 0.1 y 3.0 m)\n");
        return 0;
    }
    return 1;
}

// Valida que el sexo sea 'M' o 'F'
int validar_sexo(char sexo) {
    // Solo acepta M (masculino) o F (femenino)
    if (sexo != 'M' && sexo != 'F') {
        printf("\n✗ Error: Sexo inválido (debe ser M o F)\n");
        return 0;
    }
    return 1;
}

// Verifica que un string no esté vacío
int validar_string_vacio(const char *str) {
    // Usa strlen para verificar longitud
    if (strlen(str) == 0) {
        printf("\n✗ Error: El campo no puede estar vacío\n");
        return 0;
    }
    return 1;
}

// Valida que el teléfono tenga al menos 7 dígitos
int validar_telefono(const char *telefono) {
    // Teléfonos válidos tienen mínimo 7 caracteres
    if (strlen(telefono) < 7) {
        printf("\n✗ Error: Teléfono inválido (mínimo 7 dígitos)\n");
        return 0;
    }
    return 1;
}

// Valida que el tipo de teléfono sea uno de los permitidos
int validar_tipo_telefono(const char *tipo) {
    // Lista de tipos válidos: personal, trabajo, casa, emergencia
    if (strcmp(tipo, "personal") != 0 &&
        strcmp(tipo, "trabajo") != 0 &&
        strcmp(tipo, "casa") != 0 &&
        strcmp(tipo, "emergencia") != 0) {
        printf("\n✗ Error: Tipo de teléfono inválido\n");
        printf("   Tipos válidos: personal, trabajo, casa, emergencia\n");
        return 0;
    }
    return 1;
}

// Pide confirmación al usuario para acciones importantes
int confirmar_accion(const char *mensaje) {
    char confirmacion; // Variable para almacenar respuesta
    
    printf("%s (s/n): ", mensaje); // Muestra mensaje personalizado
    limpiar_buffer();              // Limpia buffer de entrada
    scanf("%c", &confirmacion);    // Lee la respuesta
    
    // Retorna 1 si es 's' o 'S', 0 en caso contrario
    return (confirmacion == 's' || confirmacion == 'S') ? 1 : 0;
}