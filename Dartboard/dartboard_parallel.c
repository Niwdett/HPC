#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <stdint.h>

// Estructura para la información de cada hilo
typedef struct {
    pthread_t tid;          // Identificador del hilo
    long long successes;    // Dardos que cayeron dentro del círculo
    long long attempts;     // Número de dardos asignados a este hilo
    double scale;           // Factor de normalización para rand()
    char pad[32];           // Padding para evitar false sharing
} __attribute__((aligned(64))) worker_t;

// Prototipo de la función de hilo
void* estimate_pi(void* arg);

int main(int argc, char *argv[]) {
    if (argc < 3) {
        return EXIT_FAILURE;
    }

    unsigned long long total_darts = atoll(argv[1]);
    int nthreads = atoi(argv[2]);
    if (total_darts == 0 || nthreads <= 0) return EXIT_FAILURE;

    worker_t workers[nthreads];
    void *retval;
    long long total_hits = 0;
    double factor = 1.0 / RAND_MAX;
    unsigned long long darts_per_thread = total_darts / nthreads;

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Crear los hilos
    for (int i = 0; i < nthreads; i++) {
        workers[i].scale = factor;
        workers[i].attempts = darts_per_thread;
        workers[i].successes = 0;
        if (pthread_create(&workers[i].tid, NULL, estimate_pi, &workers[i]) != 0) {
            perror("pthread_create");
            exit(EXIT_FAILURE);
        }
    }

    // Esperar a que terminen los hilos
    for (int i = 0; i < nthreads; i++) {
        pthread_join(workers[i].tid, &retval);
    }

    // Recolectar resultados
    for (int i = 0; i < nthreads; i++) {
        total_hits += workers[i].successes;
    }

    // double pi_estimate = (4.0 * total_hits) / (double) total_darts; // opcional

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) +
                     (end.tv_nsec - start.tv_nsec) / 1e9;

    // ✅ Solo imprimimos el tiempo en formato limpio
    printf("%.6f,\n", elapsed);

    return EXIT_SUCCESS;
}

// Función que ejecuta cada hilo
void* estimate_pi(void* arg) {
    worker_t *data = (worker_t*) arg;
    unsigned int seed = time(NULL) ^ (uintptr_t)pthread_self();
    for (long long i = 0; i < data->attempts; i++) {
        double x = rand_r(&seed) * data->scale;
        double y = rand_r(&seed) * data->scale;
        if (x * x + y * y < 1.0) {
            data->successes++;
        }
    }
    return NULL;
}
