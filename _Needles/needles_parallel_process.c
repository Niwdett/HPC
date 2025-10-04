#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <time.h>
#include <stdint.h>

#define HANDLE_ERROR(msg) do { perror(msg); exit(EXIT_FAILURE); } while (0)

struct process_info {
    unsigned long long crosses;
    char padding[56]; // Evita false sharing
} __attribute__((aligned(64)));

struct shared_data {
    int counter;
    pthread_mutex_t lock;
};

// ---- Prototipos ----
void init_shared_data(int *fd, struct shared_data **ptr);
void init_process_info(int *fd, struct process_info **ptr, int processes);
void init_mutex(struct shared_data *ptr);

int main(int argc, char *argv[]) {
    if (argc < 3) return EXIT_FAILURE;

    unsigned long long total_intentos = atoll(argv[1]);
    int n_procesos = atoi(argv[2]);
    if (total_intentos == 0 || n_procesos == 0) return EXIT_FAILURE;

    // Parámetros del experimento
    const double distancia = 1.0;   // separación entre líneas
    const double longitud = 0.5;    // longitud de la aguja
    unsigned long long intentos_por_proceso = total_intentos / n_procesos;

    // Factores de escala para aleatorios
    double escala_x = distancia / RAND_MAX;
    double escala_theta = M_PI / RAND_MAX;

    // Variables de IPC
    int shm_fd_data, shm_fd_info;
    struct shared_data *shared;
    struct process_info *pinfo;

    init_shared_data(&shm_fd_data, &shared);
    init_process_info(&shm_fd_info, &pinfo, n_procesos);
    init_mutex(shared);

    pid_t pids[n_procesos - 1];
    int padre = getpid();

    // Medición de tiempo
    struct timespec inicio, fin;
    clock_gettime(CLOCK_MONOTONIC, &inicio);

    // Crear procesos hijos
    for (int i = 0; i < n_procesos - 1 && getpid() == padre; i++) {
        pids[i] = fork();
    }

    // Cada proceso obtiene su posición única en el array compartido
    pthread_mutex_lock(&(shared->lock));
    int id = shared->counter++;
    pthread_mutex_unlock(&(shared->lock));

    // Simulación de intentos
    unsigned int semilla = time(NULL) ^ (uintptr_t)pthread_self();
    for (unsigned long long i = 0; i < intentos_por_proceso; i++) {
        double x = rand_r(&semilla) * escala_x;
        double theta = rand_r(&semilla) * escala_theta;

        if (x - cos(theta) * (longitud / 2.0) < 0.0 ||
            x + cos(theta) * (longitud / 2.0) > distancia) {
            pinfo[id].crosses++;
        }
    }

    // Hijos terminan aquí
    if (getpid() != padre) return EXIT_SUCCESS;

    // Padre espera a los hijos
    for (int i = 0; i < n_procesos - 1; i++) {
        waitpid(pids[i], NULL, 0);
    }

    // Agregar resultados
    unsigned long long total_crosses = 0;
    for (int i = 0; i < n_procesos; i++) {
        total_crosses += pinfo[i].crosses;
    }

    // double pi_estimado = (longitud * (double)total_intentos) / (distancia * (double)total_crosses); // opcional

    // Tiempo
    clock_gettime(CLOCK_MONOTONIC, &fin);
    double duracion = (fin.tv_sec - inicio.tv_sec) +
                      (fin.tv_nsec - inicio.tv_nsec) / 1e9;

    // ✅ Solo imprimir tiempo en formato limpio
    printf("%.6f,\n", duracion);

    // Limpiar memoria compartida
    shm_unlink("/shm_data_needles");
    shm_unlink("/pinfo_data_needles");

    return EXIT_SUCCESS;
}

// ---- Funciones auxiliares ----
void init_shared_data(int *fd, struct shared_data **ptr) {
    *fd = shm_open("/shm_data_needles", O_CREAT | O_RDWR | O_EXCL, 0600);
    if (*fd == -1) HANDLE_ERROR("shm_open");
    if (ftruncate(*fd, sizeof(struct shared_data)) == -1) HANDLE_ERROR("ftruncate");

    *ptr = mmap(NULL, sizeof(struct shared_data), PROT_READ | PROT_WRITE, MAP_SHARED, *fd, 0);
    if (*ptr == MAP_FAILED) HANDLE_ERROR("mmap");
}

void init_process_info(int *fd, struct process_info **ptr, int processes) {
    *fd = shm_open("/pinfo_data_needles", O_CREAT | O_RDWR | O_EXCL, 0666);
    if (*fd == -1) HANDLE_ERROR("shm_open");
    if (ftruncate(*fd, processes * sizeof(struct process_info)) == -1) HANDLE_ERROR("ftruncate");

    *ptr = mmap(NULL, processes * sizeof(struct process_info),
                PROT_READ | PROT_WRITE, MAP_SHARED, *fd, 0);
    if (*ptr == MAP_FAILED) HANDLE_ERROR("mmap");
}

void init_mutex(struct shared_data *ptr) {
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&(ptr->lock), &attr);
    pthread_mutexattr_destroy(&attr);
    ptr->counter = 0;
}
