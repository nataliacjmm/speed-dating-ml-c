#ifndef KNN_H
#define KNN_H

#include <stdio.h>

typedef struct {
    double *v;   /* atributos (sin la etiqueta) */
    int match;   /* etiqueta: 1 = match, 0 = no match */
} Dato;

typedef struct {
    Dato *filas;
    int cantidadFilas;
    int cantidadAtributos;   /* columnas del CSV menos la etiqueta */
    char **nombres;          /* nombres de los atributos */
} Dataset;

typedef struct {
    int vp, vn, fp, fn;
} Confusion;

/* Datos */
int leerDatos(const char *ruta, Dataset *ds);
void liberarDataset(Dataset *ds);
void contarMatch(const Dataset *ds, int *matchCount, int *noMatchCount);

/* Particion estratificada y reproducible. Los conjuntos resultantes son copias. */
int dividirEstratificado(const Dataset *ds, double fraccionPrueba, unsigned int semilla,
                         Dataset *entrenamiento, Dataset *prueba);
/* Submuestrea la clase mayoritaria al azar hasta igualar las dos clases. */
int equilibrar(const Dataset *ds, unsigned int semilla, Dataset *salida);

/* Normalizacion Min-Max: se ajusta SOLO con entrenamiento. */
void ajustarMinMax(const Dataset *ds, double *minimos, double *maximos);
void normalizarFila(double *v, int n, const double *minimos, const double *maximos);
void normalizarDataset(Dataset *ds, const double *minimos, const double *maximos);

/* Modelo y evaluacion */
double calcular_dis(const double *a, const double *b, int n);
int knn(const Dataset *entrenamiento, const double *v, int k);
Confusion evaluar(const Dataset *entrenamiento, const Dataset *prueba, int k);
double exactitudEquilibrada(Confusion c);
void imprimirMetricas(Confusion c);
/* Elige k por validacion cruzada estratificada usando solo entrenamiento. */
int elegirK(const Dataset *entrenamiento, const int *candidatos, int n, int pliegues,
            unsigned int semilla, int detalle);

void *reservar(size_t bytes);

#endif
