#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define COUNTER_THREADS 2
#define WORKER_THREADS 5
#define PERMITS 2

double get_time_in_seconds(void);

static void print_result(const char *name, long long actual, double seconds);

static long long iterations = 10000;
static volatile long long unsafe_counter;
static long long mutex_counter;
static atomic_llong atomic_counter;
static pthread_mutex_t counter_mutex = PTHREAD_MUTEX_INITIALIZER;
static sem_t slots;

static void *increment_unsafe(void *argument)
{
    (void)argument;

    for (long long i = 0; i < iterations; i++) {
        unsafe_counter++;
    }

    return NULL;
}

static void *increment_mutex(void *argument)
{
    (void)argument;

    for (long long i = 0; i < iterations; i++) {
        pthread_mutex_lock(&counter_mutex);
        mutex_counter++;
        pthread_mutex_unlock(&counter_mutex);
    }

    return NULL;
}

static void *increment_atomic(void *argument)
{
    (void)argument;

    for (long long i = 0; i < iterations; i++) {
        atomic_fetch_add(&atomic_counter, 1);
    }

    return NULL;
}

static double run_counter(void *(*worker)(void *))
{
    pthread_t threads[COUNTER_THREADS];
    int created = 0;
    double start = get_time_in_seconds();

    for (int i = 0; i < COUNTER_THREADS; i++) {
        int error = pthread_create(&threads[i], NULL, worker, NULL);

        if (error != 0) {
            fprintf(stderr, "pthread_create: %s\n",
                    strerror(error));
            break;
        }

        created++;
    }

    for (int i = 0; i < created; i++) {
        int error = pthread_join(threads[i], NULL);

        if (error != 0) {
            fprintf(stderr, "pthread_join: %s\n",
                    strerror(error));
            return -1.0;
        }
    }

    if (created != COUNTER_THREADS) {
        return -1.0;
    }

    return get_time_in_seconds() - start;
}

static void *semaphore_worker(void *argument)
{
    int number = *(int *)argument;

    while (sem_wait(&slots) == -1) {
        if (errno == EINTR) {
            continue;
        }

        perror("sem_wait");
        return NULL;
    }

    printf("Worker %d: started\n", number);
    fflush(stdout);

    sleep(1);

    printf("Worker %d: finished\n", number);
    fflush(stdout);

    if (sem_post(&slots) == -1) {
        perror("sem_post");
    }

    return NULL;
}

static void run_semaphore_demo(void)
{
    pthread_t threads[WORKER_THREADS];
    int numbers[WORKER_THREADS];
    int created = 0;

    if (sem_init(&slots, 0, PERMITS) == -1) {
        perror("sem_init");
        return;
    }

    printf("\nSemaphore demonstration\n");
    printf("Workers: %d; permits: %d\n",
           WORKER_THREADS, PERMITS);

    for (int i = 0; i < WORKER_THREADS; i++) {
        numbers[i] = i + 1;

        int error = pthread_create(
            &threads[i], NULL, semaphore_worker, &numbers[i]);

        if (error != 0) {
            fprintf(stderr, "pthread_create: %s\n",
                    strerror(error));
            break;
        }

        created++;
    }

    for (int i = 0; i < created; i++) {
        int error = pthread_join(threads[i], NULL);

        if (error != 0) {
            fprintf(stderr, "pthread_join: %s\n",
                    strerror(error));
        }
    }

    if (sem_destroy(&slots) == -1) {
        perror("sem_destroy");
    }
}

int main(int argc, char **argv)
{
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [iterations_per_thread]\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    if (argc == 2) {
        char *end = NULL;
        errno = 0;
        long long value = strtoll(argv[1], &end, 10);

        if (errno != 0 || end == argv[1] || *end != '\0'
            || value <= 0
            || value > LLONG_MAX / COUNTER_THREADS) {
            fprintf(stderr, "Invalid iterations value\n");
            return EXIT_FAILURE;
        }

        iterations = value;
    }

    int correct = 1;
    long long expected = iterations * COUNTER_THREADS;

    printf("Iterations per thread: %lld; threads: %d\n",
           iterations, COUNTER_THREADS);
    printf("%-22s %14s %14s %12s\n",
           "Method", "Expected", "Actual", "Time, ms");

    unsafe_counter = 0;
    double elapsed = run_counter(increment_unsafe);

    if (elapsed >= 0) {
        print_result("No synchronization",
                     unsafe_counter, elapsed);
    } else {
        correct = 0;
    }

    mutex_counter = 0;
    elapsed = run_counter(increment_mutex);

    if (elapsed >= 0) {
        print_result("Mutex", mutex_counter, elapsed);
        correct = correct && (mutex_counter == expected);
    } else {
        correct = 0;
    }

    atomic_init(&atomic_counter, 0);
    elapsed = run_counter(increment_atomic);

    if (elapsed >= 0) {
        long long actual = atomic_load(&atomic_counter);
        print_result("Atomic", actual, elapsed);
        correct = correct && (actual == expected);
    } else {
        correct = 0;
    }

    run_semaphore_demo();

    pthread_mutex_destroy(&counter_mutex);

    return correct ? EXIT_SUCCESS : EXIT_FAILURE;
}

double get_time_in_seconds(void)
{
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) == -1) {
        perror("clock_gettime");
        return 0.0;
    }

    return (double)now.tv_sec
         + (double)now.tv_nsec / 1000000000.0;
}

static void print_result(const char *name,
                         long long actual, double seconds)
{
    printf("%-22s %14lld %14lld %12.3f\n",
           name, iterations * COUNTER_THREADS,
           actual, seconds * 1000.0);
}
