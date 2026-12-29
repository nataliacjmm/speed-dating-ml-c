/* Predice un caso introducido por teclado, normalizado con los minimos y
   maximos de entrenamiento. Uso: ./interactivo [k] */
#include <stdio.h>
#include <stdlib.h>

#include "knn.h"

#define SEMILLA 42

int main(int argc, char **argv) {
    char linea[128];
    int k = argc > 1 ? atoi(argv[1]) : 51;
    Dataset datos, entrenamiento;

    if (k < 1 || k % 2 == 0) {
        fprintf(stderr, "k debe ser impar y positivo\n");
        return 1;
    }
    if (!leerDatos("sdDESORDEN.csv", &datos)) return 1;
    equilibrar(&datos, SEMILLA, &entrenamiento);

    int n = datos.cantidadAtributos, completo = 1;
    double *minimos = reservar(n * sizeof(double));
    double *maximos = reservar(n * sizeof(double));
    double *v = reservar(n * sizeof(double));
    ajustarMinMax(&entrenamiento, minimos, maximos);
    normalizarDataset(&entrenamiento, minimos, maximos);

    printf("Introduce los datos (entre parentesis, rango visto en entrenamiento).\n");
    for (int j = 0; j < n && completo; j++) {
        for (;;) {
            char *fin;
            printf("%s (%g a %g): ", datos.nombres[j], minimos[j], maximos[j]);
            fflush(stdout);
            if (!fgets(linea, sizeof(linea), stdin)) {
                completo = 0;
                break;
            }
            v[j] = strtod(linea, &fin);
            if (fin != linea && (*fin == '\n' || *fin == '\r' || *fin == '\0') &&
                v[j] >= minimos[j] && v[j] <= maximos[j]) break;
            printf("Valor no valido, prueba otra vez.\n");
        }
    }
    if (completo) {
        normalizarFila(v, n, minimos, maximos);
        printf("\nPrediccion: %s\n", knn(&entrenamiento, v, k) ? "match (1)" : "no match (0)");
    } else {
        fprintf(stderr, "\nEntrada incompleta\n");
    }

    free(minimos);
    free(maximos);
    free(v);
    liberarDataset(&datos);
    liberarDataset(&entrenamiento);
    return completo ? 0 : 1;
}
