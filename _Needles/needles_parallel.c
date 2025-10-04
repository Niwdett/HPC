#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <pthread.h>
#include <time.h>
#include <stdint.h>

// Información que cada hilo manejará
struct thread_info {
    pthread_t id;
    unsigned long long crosses;  // cantidad de cruces detectados
    unsigned long long tries;    // intentos asignados
    double floor;
    double needle;
    double x_factor;
    double theta_factor;
} __attribute__((aligned(64)));

// Prototipo
void* simulate_needles(void* arg);

int main(int argc, char *argv[]) {
    if (argc < 3) return EXIT_FAILURE;

    unsigned long long n = atoll(argv[1]); // número de intentos
    unsigned int threads = atoi(argv[2]);  // número de hilos

    if (n == 0 || threads == 0) return EXIT_FAILURE;

    const double floor = 1.0;
    const double needle = 0.5;
    unsigned long long tries_per_thread = n / threads;

    double x_factor = floor / RAND_MAX;
    double theta_factor = M_PI / RAND_MAX;

    struct thread_info tinfo[threads];
    void *res;

    // Tiempo inicio
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Crear hilos
    for (unsigned int i = 0; i < threads; i++) {
        tinfo[i].floor = floor;
        tinfo[i].needle = needle;
        tinfo[i].tries = tries_per_thread;
        tinfo[i].crosses = 0;
        tinfo[i].x_factor = x_factor;
        tinfo[i].theta_factor = theta_factor;

        if (pthread_create(&tinfo[i].id, NULL, simulate_needles, &tinfo[i]) != 0) {
            perror("Error creando hilo");
            return EXIT_FAILURE;
        }
    }

    // Esperar hilos
    for (unsigned int i = 0; i < threads; i++) {
        pthread_join(tinfo[i].id, &res);
    }

    // Sumar resultados
    unsigned long long total_crosses = 0;
    for (unsigned int i = 0; i < threads; i++) {
        total_crosses += tinfo[i].crosses;
    }

    // double pi_estimate = (needle * (double)n) / ((double)total_crosses * floor); // opcional

    // Tiempo fin
    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) +
                     (end.tv_nsec - start.tv_nsec) / 1e9;

    // ✅ Solo imprimir tiempo en formato limpio
    printf("%.6f,\n", elapsed);

    return EXIT_SUCCESS;
}

void* simulate_needles(void* arg) {
    struct thread_info *info = arg;
    unsigned int seed = time(NULL) ^ (uintptr_t)pthread_self(); // semilla única

    for (unsigned long long i = 0; i < info->tries; i++) {
        double x = rand_r(&seed) * info->x_factor;
        double theta = rand_r(&seed) * info->theta_factor;

        if (x - cos(theta) * (info->needle / 2.0) < 0.0 ||
            x + cos(theta) * (info->needle / 2.0) > info->floor) {
            info->crosses++;
        }
    }

    return NULL;
}
