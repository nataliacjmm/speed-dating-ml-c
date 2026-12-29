/* Evalua el KNN con datos que el modelo no ha visto.
   Uso: ./precision [k] [semilla]     (sin k, se elige por validacion cruzada) */
#include <stdio.h>
#include <stdlib.h>

#include "knn.h"

int main(int argc, char **argv) {
    const int candidatos[] = {1, 3, 5, 7, 11, 15, 21, 31, 41, 51};
    const int n = sizeof(candidatos) / sizeof(candidatos[0]);
    int k = argc > 1 ? atoi(argv[1]) : 0;
    unsigned int semilla = argc > 2 ? (unsigned int)strtoul(argv[2], NULL, 10) : 42;
    Dataset datos, entrenamiento, prueba, equilibrado;
    int positivos, negativos;

    if (argc > 1 && (k < 0 || (k > 0 && k % 2 == 0))) {
        fprintf(stderr, "k debe ser impar y positivo (0 = elegir automaticamente)\n");
        return 1;
    }
    if (!leerDatos("sdDESORDEN.csv", &datos)) return 1;

    dividirEstratificado(&datos, 0.2, semilla, &entrenamiento, &prueba);
    if (k == 0) {
        printf("Validacion cruzada (5 pliegues, solo entrenamiento):\n");
        k = elegirK(&entrenamiento, candidatos, n, 5, semilla, 1);
    }

    /* Solo se equilibra entrenamiento: la prueba conserva la proporcion real. */
    equilibrar(&entrenamiento, semilla, &equilibrado);
    double *minimos = reservar(datos.cantidadAtributos * sizeof(double));
    double *maximos = reservar(datos.cantidadAtributos * sizeof(double));
    ajustarMinMax(&equilibrado, minimos, maximos);
    normalizarDataset(&equilibrado, minimos, maximos);
    normalizarDataset(&prueba, minimos, maximos);

    contarMatch(&equilibrado, &positivos, &negativos);
    printf("\nEntrenamiento: %d filas (%d match / %d no match)\n", equilibrado.cantidadFilas, positivos, negativos);
    contarMatch(&prueba, &positivos, &negativos);
    printf("Prueba:        %d filas (%d match / %d no match)\n", prueba.cantidadFilas, positivos, negativos);
    printf("k = %d, semilla = %u\n\n", k, semilla);
    imprimirMetricas(evaluar(&equilibrado, &prueba, k));

    free(minimos);
    free(maximos);
    liberarDataset(&datos);
    liberarDataset(&entrenamiento);
    liberarDataset(&prueba);
    liberarDataset(&equilibrado);
    return 0;
}
