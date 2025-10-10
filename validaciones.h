#ifndef VALIDACIONES_H
#define VALIDACIONES_H

// Validaciones numéricas
int validar_peso(float peso);              // Valida rango de peso (1-500 kg)
int validar_estatura(float estatura);      // Valida rango de estatura (0.1-3.0 m)
int validar_sexo(char sexo);               // Valida que sea 'M' o 'F'

// Validaciones de strings
int validar_string_vacio(const char *str); // Verifica que no esté vacío
int validar_telefono(const char *telefono); // Valida longitud mínima
int validar_tipo_telefono(const char *tipo); // Valida tipos permitidos

// Validación de confirmación
int confirmar_accion(const char *mensaje);  // Pregunta s/n al usuario

#endif