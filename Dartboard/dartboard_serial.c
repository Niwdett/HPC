#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        return 1; // No se dieron suficientes argumentos
    }

    unsigned long long int n = atoll(argv[1]);
    if (n == 0) {
        return 1; // Iteraciones inválidas
    }

    srand(time(NULL)); // Semilla aleatoria

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    unsigned long long int puntos_en_circulo = 0;
    const double escala = 1.0 / RAND_MAX;

    for (unsigned long long int i = 0; i < n; i++) {
        double x = rand() * escala;
        double y = rand() * escala;

        if ((x * x + y * y) < 1.0) {
            puntos_en_circulo++;
        }
    }

    // double pi_estimado = (4.0 * puntos_en_circulo) / n; // opcional

    clock_gettime(CLOCK_MONOTONIC, &end);
    double tiempo = (end.tv_sec - start.tv_sec) +
                    (end.tv_nsec - start.tv_nsec) / 1e9;

    // ✅ Formato limpio para el parser
    printf("%.6f,\n", tiempo);

    return 0;
}
