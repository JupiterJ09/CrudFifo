#ifndef HOSPITAL_H
#define HOSPITAL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Definiciones de constantes
#define FIFO_SERVER "/tmp/hospital_server"
#define FIFO_CLIENT "/tmp/hospital_client"
#define BUFFER_SIZE 2048

// Estructuras de datos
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

// Estructura de mensajes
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

#endif // HOSPITAL_H