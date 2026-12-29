#include "knn.h"

#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define LONGITUD_MAXIMA_LINEA 4096
#define MAX_COLUMNAS 128

void *reservar(size_t bytes) {
    void *p = calloc(1, bytes ? bytes : 1);
    if (!p) {
        fprintf(stderr, "Sin memoria\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

/* ---------- Lectura ---------- */

/* Separa por ';' conservando los campos vacios. strtok los salta y
   desplazaria las columnas siguientes. */
static int separar(char *linea, char **campos, int maximo) {
    int n = 0;
    linea[strcspn(linea, "\r\n")] = '\0';
    while (n < maximo) {
        campos[n++] = linea;
        char *sep = strchr(linea, ';');
        if (!sep) return n;
        *sep = '\0';
        linea = sep + 1;
    }
    return maximo + 1;
}

/* Columnas puntuadas de 0 a 10: todas salvo estas tres. */
static int esPuntuacion(const char *nombre) {
    return strcmp(nombre, "gender") != 0 && strcmp(nombre, "d_age") != 0 &&
           strcmp(nombre, "interests_correlate") != 0;
}

static void anadirFila(Dataset *ds, int *capacidad, const double *v, int match) {
    if (ds->cantidadFilas == *capacidad) {
        *capacidad = *capacidad ? *capacidad * 2 : 256;
        Dato *nuevas = realloc(ds->filas, *capacidad * sizeof(Dato));
        if (!nuevas) {
            fprintf(stderr, "Sin memoria\n");
            exit(EXIT_FAILURE);
        }
        ds->filas = nuevas;
    }
    Dato *d = &ds->filas[ds->cantidadFilas++];
    d->v = reservar(ds->cantidadAtributos * sizeof(double));
    memcpy(d->v, v, ds->cantidadAtributos * sizeof(double));
    d->match = match;
}

static char *copiarTexto(const char *s) {
    return strcpy(reservar(strlen(s) + 1), s);
}

int leerDatos(const char *ruta, Dataset *ds) {
    char linea[LONGITUD_MAXIMA_LINEA];
    char *campos[MAX_COLUMNAS];
    double v[MAX_COLUMNAS];
    int capacidad = 0, descartadas = 0;

    memset(ds, 0, sizeof(*ds));
    FILE *archivo = fopen(ruta, "r");
    if (!archivo) {
        fprintf(stderr, "Error al abrir %s\n", ruta);
        return 0;
    }
    if (!fgets(linea, sizeof(linea), archivo)) {
        fprintf(stderr, "%s esta vacio\n", ruta);
        fclose(archivo);
        return 0;
    }

    char *inicio = strncmp(linea, "\xEF\xBB\xBF", 3) == 0 ? linea + 3 : linea;
    int columnas = separar(inicio, campos, MAX_COLUMNAS);
    if (columnas < 2 || columnas > MAX_COLUMNAS || strcmp(campos[columnas - 1], "match") != 0) {
        fprintf(stderr, "%s: la ultima columna debe ser 'match'\n", ruta);
        fclose(archivo);
        return 0;
    }
    ds->cantidadAtributos = columnas - 1;
    ds->nombres = reservar(ds->cantidadAtributos * sizeof(char *));
    for (int j = 0; j < ds->cantidadAtributos; j++) ds->nombres[j] = copiarTexto(campos[j]);

    while (fgets(linea, sizeof(linea), archivo)) {
        int valida = separar(linea, campos, MAX_COLUMNAS) == columnas;
        for (int j = 0; valida && j < columnas; j++) {
            char *fin;
            v[j] = strtod(campos[j], &fin);
            if (fin == campos[j] || *fin != '\0') valida = 0;
        }
        if (valida && v[columnas - 1] != 0 && v[columnas - 1] != 1) valida = 0;
        if (!valida) {
            descartadas++;
            continue;
        }
        /* La exportacion original perdio la coma decimal: 6.5 aparece como 65. */
        for (int j = 0; j < ds->cantidadAtributos; j++) {
            if (esPuntuacion(ds->nombres[j]) && v[j] > 10) v[j] /= 10;
        }
        anadirFila(ds, &capacidad, v, (int)v[columnas - 1]);
    }
    fclose(archivo);
    if (descartadas) fprintf(stderr, "%s: %d filas incompletas descartadas\n", ruta, descartadas);
    if (ds->cantidadFilas == 0) {
        fprintf(stderr, "%s no tiene filas validas\n", ruta);
        liberarDataset(ds);
        return 0;
    }
    return 1;
}

void liberarDataset(Dataset *ds) {
    for (int i = 0; i < ds->cantidadFilas; i++) free(ds->filas[i].v);
    if (ds->nombres) {
        for (int j = 0; j < ds->cantidadAtributos; j++) free(ds->nombres[j]);
    }
    free(ds->filas);
    free(ds->nombres);
    memset(ds, 0, sizeof(*ds));
}

void contarMatch(const Dataset *ds, int *matchCount, int *noMatchCount) {
    *matchCount = 0;
    for (int i = 0; i < ds->cantidadFilas; i++) *matchCount += ds->filas[i].match;
    *noMatchCount = ds->cantidadFilas - *matchCount;
}

/* ---------- Particion ---------- */

/* Generador propio: rand() da secuencias distintas en Windows y Linux. */
static unsigned int aleatorio(unsigned int *estado) {
    *estado ^= *estado << 13;
    *estado ^= *estado >> 17;
    *estado ^= *estado << 5;
    return *estado;
}

/* Devuelve los indices de una clase, barajados (Fisher-Yates). */
static int *indicesBarajados(const Dataset *ds, int clase, unsigned int *estado, int *cantidad) {
    int *idx = reservar(ds->cantidadFilas * sizeof(int));
    int n = 0;
    for (int i = 0; i < ds->cantidadFilas; i++) {
        if (ds->filas[i].match == clase) idx[n++] = i;
    }
    for (int i = n - 1; i > 0; i--) {
        int j = (int)(aleatorio(estado) % (unsigned int)(i + 1));
        int t = idx[i];
        idx[i] = idx[j];
        idx[j] = t;
    }
    *cantidad = n;
    return idx;
}

static void iniciarComo(const Dataset *origen, Dataset *ds) {
    memset(ds, 0, sizeof(*ds));
    ds->cantidadAtributos = origen->cantidadAtributos;
    ds->nombres = reservar(ds->cantidadAtributos * sizeof(char *));
    for (int j = 0; j < ds->cantidadAtributos; j++) ds->nombres[j] = copiarTexto(origen->nombres[j]);
}

int dividirEstratificado(const Dataset *ds, double fraccionPrueba, unsigned int semilla,
                         Dataset *entrenamiento, Dataset *prueba) {
    unsigned int estado = semilla ? semilla : 1;
    int capE = 0, capP = 0;
    iniciarComo(ds, entrenamiento);
    iniciarComo(ds, prueba);
    for (int clase = 0; clase < 2; clase++) {
        int n;
        int *idx = indicesBarajados(ds, clase, &estado, &n);
        int nPrueba = (int)(n * fraccionPrueba + 0.5);
        for (int i = 0; i < n; i++) {
            const Dato *d = &ds->filas[idx[i]];
            if (i < nPrueba) anadirFila(prueba, &capP, d->v, d->match);
            else anadirFila(entrenamiento, &capE, d->v, d->match);
        }
        free(idx);
    }
    return entrenamiento->cantidadFilas > 0 && prueba->cantidadFilas > 0;
}

int equilibrar(const Dataset *ds, unsigned int semilla, Dataset *salida) {
    unsigned int estado = semilla ? semilla : 1;
    int positivos, negativos, capacidad = 0;
    contarMatch(ds, &positivos, &negativos);
    int porClase = positivos < negativos ? positivos : negativos;
    iniciarComo(ds, salida);
    for (int clase = 0; clase < 2; clase++) {
        int n;
        int *idx = indicesBarajados(ds, clase, &estado, &n);
        for (int i = 0; i < porClase; i++) {
            const Dato *d = &ds->filas[idx[i]];
            anadirFila(salida, &capacidad, d->v, d->match);
        }
        free(idx);
    }
    return porClase > 0;
}

/* ---------- Normalizacion ---------- */

void ajustarMinMax(const Dataset *ds, double *minimos, double *maximos) {
    for (int j = 0; j < ds->cantidadAtributos; j++) {
        minimos[j] = DBL_MAX;
        maximos[j] = -DBL_MAX;   /* DBL_MIN es el menor POSITIVO, no el mas negativo */
        for (int i = 0; i < ds->cantidadFilas; i++) {
            double x = ds->filas[i].v[j];
            if (x < minimos[j]) minimos[j] = x;
            if (x > maximos[j]) maximos[j] = x;
        }
    }
}

void normalizarFila(double *v, int n, const double *minimos, const double *maximos) {
    for (int j = 0; j < n; j++) {
        double rango = maximos[j] - minimos[j];
        v[j] = rango > 0 ? (v[j] - minimos[j]) / rango : 0.5;
    }
}

void normalizarDataset(Dataset *ds, const double *minimos, const double *maximos) {
    for (int i = 0; i < ds->cantidadFilas; i++) {
        normalizarFila(ds->filas[i].v, ds->cantidadAtributos, minimos, maximos);
    }
}

/* ---------- KNN ---------- */

double calcular_dis(const double *a, const double *b, int n) {
    double dist = 0;
    for (int i = 0; i < n; i++) {
        double d = a[i] - b[i];
        dist += d * d;
    }
    return sqrt(dist);
}

int knn(const Dataset *entrenamiento, const double *v, int k) {
    if (k > entrenamiento->cantidadFilas) k = entrenamiento->cantidadFilas;
    double *distancias = reservar(k * sizeof(double));   /* k mejores, de menor a mayor */
    int *etiquetas = reservar(k * sizeof(int));
    int encontrados = 0, votos = 0;

    for (int i = 0; i < entrenamiento->cantidadFilas; i++) {
        double d = calcular_dis(v, entrenamiento->filas[i].v, entrenamiento->cantidadAtributos);
        if (encontrados == k && d >= distancias[k - 1]) continue;
        int p = encontrados < k ? encontrados++ : k - 1;
        while (p > 0 && distancias[p - 1] > d) {
            distancias[p] = distancias[p - 1];
            etiquetas[p] = etiquetas[p - 1];
            p--;
        }
        distancias[p] = d;
        etiquetas[p] = entrenamiento->filas[i].match;
    }
    for (int i = 0; i < encontrados; i++) votos += etiquetas[i];
    free(distancias);
    free(etiquetas);
    return 2 * votos > encontrados;
}

/* ---------- Evaluacion ---------- */

Confusion evaluar(const Dataset *entrenamiento, const Dataset *prueba, int k) {
    Confusion c = {0, 0, 0, 0};
    for (int i = 0; i < prueba->cantidadFilas; i++) {
        int prediccion = knn(entrenamiento, prueba->filas[i].v, k);
        if (prueba->filas[i].match) prediccion ? c.vp++ : c.fn++;
        else prediccion ? c.fp++ : c.vn++;
    }
    return c;
}

static double ratio(double a, double b) { return b > 0 ? a / b : 0; }

double exactitudEquilibrada(Confusion c) {
    return (ratio(c.vp, c.vp + c.fn) + ratio(c.vn, c.vn + c.fp)) / 2;
}

void imprimirMetricas(Confusion c) {
    int total = c.vp + c.vn + c.fp + c.fn;
    int mayoria = c.vp + c.fn > c.vn + c.fp ? c.vp + c.fn : c.vn + c.fp;
    printf("                 Pred. match  Pred. no match\n");
    printf("Real match       %11d  %14d\n", c.vp, c.fn);
    printf("Real no match    %11d  %14d\n\n", c.fp, c.vn);
    printf("Exactitud (accuracy):        %.3f  (clase mayoritaria: %.3f)\n",
           ratio(c.vp + c.vn, total), ratio(mayoria, total));
    printf("Exactitud equilibrada:       %.3f  (azar: 0.500)\n", exactitudEquilibrada(c));
    printf("Sensibilidad (recall):       %.3f\n", ratio(c.vp, c.vp + c.fn));
    printf("Especificidad:               %.3f\n", ratio(c.vn, c.vn + c.fp));
    printf("Precision (VPP):             %.3f  (prevalencia: %.3f)\n",
           ratio(c.vp, c.vp + c.fp), ratio(c.vp + c.fn, total));
    printf("Valor predictivo negativo:   %.3f\n", ratio(c.vn, c.vn + c.fn));
    printf("F1:                          %.3f\n", ratio(2.0 * c.vp, 2.0 * c.vp + c.fp + c.fn));
}

int elegirK(const Dataset *entrenamiento, const int *candidatos, int n, int pliegues,
            unsigned int semilla, int detalle) {
    double *suma = reservar(n * sizeof(double));
    int na = entrenamiento->cantidadAtributos;
    double *minimos = reservar(na * sizeof(double)), *maximos = reservar(na * sizeof(double));
    int *pliegue = reservar(entrenamiento->cantidadFilas * sizeof(int));
    unsigned int estado = semilla ? semilla : 1;

    for (int clase = 0; clase < 2; clase++) {
        int m;
        int *idx = indicesBarajados(entrenamiento, clase, &estado, &m);
        for (int i = 0; i < m; i++) pliegue[idx[i]] = i % pliegues;
        free(idx);
    }
    for (int p = 0; p < pliegues; p++) {
        Dataset resto, val, eq;
        int capR = 0, capV = 0;
        iniciarComo(entrenamiento, &resto);
        iniciarComo(entrenamiento, &val);
        for (int i = 0; i < entrenamiento->cantidadFilas; i++) {
            const Dato *d = &entrenamiento->filas[i];
            if (pliegue[i] == p) anadirFila(&val, &capV, d->v, d->match);
            else anadirFila(&resto, &capR, d->v, d->match);
        }
        equilibrar(&resto, semilla + p + 1, &eq);
        ajustarMinMax(&eq, minimos, maximos);
        normalizarDataset(&eq, minimos, maximos);
        normalizarDataset(&val, minimos, maximos);
        for (int i = 0; i < n; i++) suma[i] += exactitudEquilibrada(evaluar(&eq, &val, candidatos[i]));
        liberarDataset(&resto);
        liberarDataset(&val);
        liberarDataset(&eq);
    }
    int mejor = 0;
    for (int i = 0; i < n; i++) {
        if (detalle) printf("  k=%-3d exactitud equilibrada = %.3f\n", candidatos[i], suma[i] / pliegues);
        if (suma[i] > suma[mejor]) mejor = i;
    }
    int k = candidatos[mejor];
    free(suma);
    free(minimos);
    free(maximos);
    free(pliegue);
    return k;
}
