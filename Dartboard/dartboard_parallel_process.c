#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <time.h>
#include <stdint.h>

// Macro para simplificar manejo de errores
#define EXIT_ON_ERROR(msg) do { perror(msg); exit(EXIT_FAILURE);} while(0)

// Estructura para registrar los aciertos de cada proceso
typedef struct {
    long long hits;
    char pad[56]; // Evita false sharing al alinear la estructura en cache line
} __attribute__((aligned(64))) proc_info_t;

// Estructura usada para controlar el acceso concurrente
typedef struct {
    int next_index;
    pthread_mutex_t guard;
} shm_control_t;

// Prototipos de funciones auxiliares
void setup_shared_control(int *fd, shm_control_t **ptr);
void setup_shared_hits(int *fd, proc_info_t **ptr, unsigned int nproc);
void init_shared_mutex(shm_control_t *ctrl);

int main(int argc, char *argv[]) {
    if (argc < 3) return EXIT_FAILURE;

    unsigned long long total_darts = atoll(argv[1]);
    int nproc = atoi(argv[2]);
    if (total_darts == 0 || nproc <= 0) return EXIT_FAILURE;

    int parent_pid = getpid();
    int fd_ctrl, fd_hits;
    shm_control_t *ctrl;
    proc_info_t *hits_info;

    struct timespec t_start, t_end;
    double factor = 1.0 / RAND_MAX;
    unsigned long long darts_per_proc = total_darts / nproc;
    pid_t children[nproc - 1];

    // Configuración de memoria compartida
    setup_shared_control(&fd_ctrl, &ctrl);
    setup_shared_hits(&fd_hits, &hits_info, nproc);
    init_shared_mutex(ctrl);

    // Inicio de cronómetro
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    // Creación de procesos hijos
    for (int i = 0; i < nproc - 1 && getpid() == parent_pid; i++) {
        children[i] = fork();
    }

    // Reservar posición única para cada proceso
    pthread_mutex_lock(&(ctrl->guard));
    int pos = ctrl->next_index++;
    pthread_mutex_unlock(&(ctrl->guard));

    // Generación de puntos aleatorios y conteo de aciertos
    unsigned int seed = time(NULL) ^ (uintptr_t)pthread_self();
    for (unsigned long long i = 0; i < darts_per_proc; i++) {
        double x = rand_r(&seed) * factor;
        double y = rand_r(&seed) * factor;
        if (x * x + y * y < 1.0) {
            hits_info[pos].hits++;
        }
    }

    // Los hijos terminan aquí
    if (getpid() != parent_pid) exit(EXIT_SUCCESS);

    // El padre espera a los hijos
    for (int i = 0; i < nproc - 1; i++) {
        waitpid(children[i], NULL, 0);
    }

    // Agregación de resultados
    long long total_hits = 0;
    for (int i = 0; i < nproc; i++) {
        total_hits += hits_info[i].hits;
    }

    // double pi_estimate = (4.0 * total_hits) / (darts_per_proc * nproc); // opcional

    clock_gettime(CLOCK_MONOTONIC, &t_end);
    double elapsed = (t_end.tv_sec - t_start.tv_sec) +
                     (t_end.tv_nsec - t_start.tv_nsec) / 1e9;

    // ✅ Solo imprimir tiempo en segundos
    printf("%.6f,\n", elapsed);

    // Liberar memoria compartida
    shm_unlink("/dart_ctrl");
    shm_unlink("/dart_hits");

    return EXIT_SUCCESS;
}

// Funciones auxiliares
void setup_shared_control(int *fd, shm_control_t **ptr) {
    *fd = shm_open("/dart_ctrl", O_CREAT | O_RDWR | O_EXCL, 0600);
    if (*fd == -1) EXIT_ON_ERROR("shm_open ctrl");
    if (ftruncate(*fd, sizeof(shm_control_t)) == -1) EXIT_ON_ERROR("ftruncate ctrl");

    *ptr = mmap(NULL, sizeof(shm_control_t),
                PROT_READ | PROT_WRITE, MAP_SHARED, *fd, 0);
    if (*ptr == MAP_FAILED) EXIT_ON_ERROR("mmap ctrl");
}

void setup_shared_hits(int *fd, proc_info_t **ptr, unsigned int nproc) {
    *fd = shm_open("/dart_hits", O_CREAT | O_RDWR | O_EXCL, 0666);
    if (*fd == -1) EXIT_ON_ERROR("shm_open hits");
    if (ftruncate(*fd, nproc * sizeof(proc_info_t)) == -1) EXIT_ON_ERROR("ftruncate hits");

    *ptr = mmap(NULL, nproc * sizeof(proc_info_t),
                PROT_READ | PROT_WRITE, MAP_SHARED, *fd, 0);
    if (*ptr == MAP_FAILED) EXIT_ON_ERROR("mmap hits");
}

void init_shared_mutex(shm_control_t *ctrl) {
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&(ctrl->guard), &attr);
    pthread_mutexattr_destroy(&attr);
    ctrl->next_index = 0;
}
