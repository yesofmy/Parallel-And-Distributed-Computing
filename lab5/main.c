
#define _POSIX_C_SOURCE 200809L

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

double get_time_in_seconds(void);

typedef struct {
    int label;
    long count;
    double result;
} Task;

static void heavy_calculations(Task *task) {
    double x = 6464.3232;

    for (long i = 0; i < task->count; ++i) {
        x = sqrt(x * x + 0.01);
    }

    task->result = x;
}


double run_sequential(long num_of_calc, Task *task) {
    double result = 0.0;

    for (long i = 0; i < num_of_calc; ++i) {
        Task current = *task;
        current.label = (int)i;
        heavy_calculations(&current);
        result += current.result;
    }

    return result;
}

static void *heavy_calculations_for_thread(void *arg) {
    Task *task = (Task *)arg;
    heavy_calculations(task);
    return NULL;
}

double run_parallel(long num_of_calc, Task *task) {
    if (num_of_calc <= 0) {
        return 0.0;
    }

    Task *tasks = calloc((size_t)num_of_calc, sizeof(Task));
    pthread_t *threads = malloc(
        (size_t)num_of_calc * sizeof(pthread_t)
    );

    if (tasks == NULL || threads == NULL) {
        free(tasks);
        free(threads);
        return NAN;
    }

    long created = 0;

    for (long i = 0; i < num_of_calc; ++i) {
        tasks[i] = *task;
        tasks[i].label = (int)i;

        int error = pthread_create(
            &threads[i],
            NULL,
            heavy_calculations_for_thread,
            &tasks[i]
        );

        if (error != 0) {
            fprintf(stderr,
                    "pthread_create failed: %d\n", error);
            break;
        }

        created++;
    }

    for (long i = 0; i < created; ++i) {
        int error = pthread_join(threads[i], NULL);

        if (error != 0) {
            fprintf(stderr,
                    "pthread_join failed: %d\n", error);
            free(tasks);
            free(threads);
            return NAN;
        }
    }

    if (created != num_of_calc) {
        free(tasks);
        free(threads);
        return NAN;
    }

    double result = 0.0;

    for (long i = 0; i < num_of_calc; ++i) {
        result += tasks[i].result;
    }

    free(tasks);
    free(threads);

    return result;
}

double get_time_in_seconds(void) {
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);

    return (double)now.tv_sec
         + (double)now.tv_nsec / 1000000000.0;
}

static long calibrate_iterations(double target_seconds) {
    long iterations = 100000;

    while (1) {
        Task task = {
            .label = 0,
            .count = iterations,
            .result = 0.0
        };

        double before = get_time_in_seconds();
        heavy_calculations(&task);
        double elapsed = get_time_in_seconds() - before;

        if (elapsed >= target_seconds) {
            printf("Calibration time: %.3f s\n", elapsed);
            return iterations;
        }

        if (iterations > 1000000000L / 2) {
            fprintf(stderr, "Cannot calibrate iterations.\n");
            exit(EXIT_FAILURE);
        }

        if (elapsed > 0.0) {
            double factor = target_seconds / elapsed;

            if (factor > 2.0) {
                double next = (double)iterations * factor;
                if (next < (double)iterations * 2.0) {
                    next = (double)iterations * 2.0;
                }
                if (next > 1000000000.0) {
                    next = 1000000000.0;
                }
                iterations = (long)next;
            } else {
                iterations *= 2;
            }
        } else {
            iterations *= 2;
        }
    }
}

int main(void) {
    long processors_count = sysconf(_SC_NPROCESSORS_ONLN);

    if (processors_count < 1) {
        fprintf(stderr,
                "Could not determine logical processors.\n");
        return EXIT_FAILURE;
    }

    printf("Logical processors: %ld\n", processors_count);

    double target = processors_count >= 10 ? 4.0 : 6.0;
    long iterations = calibrate_iterations(target);

    printf("Iterations per calculation: %ld\n\n", iterations);

    /* P = 1, 2, round(N/2), N-1, N, N+1 */
    long values[] = {
        1,
        2,
        (processors_count + 1) / 2,
        processors_count - 1,
        processors_count,
        processors_count + 1
    };

    int total = sizeof(values) / sizeof(values[0]);

    printf("%-12s %-16s %-16s %-16s %-12s\n",
           "P", "Sequential(s)", "Parallel(s)",
           "Speedup", "Results");

    for (int i = 0; i < total; ++i) {
        long p = values[i];

        if (p < 1) {
            continue;
        }

        int duplicate = 0;

        for (int j = 0; j < i; ++j) {
            if (values[j] == p) {
                duplicate = 1;
                break;
            }
        }

        if (duplicate) {
            continue;
        }

        Task task = {
            .label = 0,
            .count = iterations,
            .result = 0.0
        };

        double before = get_time_in_seconds();
        double sequential_result = run_sequential(p, &task);
        double sequential_time =
            get_time_in_seconds() - before;

        before = get_time_in_seconds();
        double parallel_result = run_parallel(p, &task);
        double parallel_time =
            get_time_in_seconds() - before;

        if (isnan(sequential_result) || isnan(parallel_result)) {
            fprintf(stderr, "Calculation failed for P=%ld\n", p);
            return EXIT_FAILURE;
        }

        double speedup = sequential_time / parallel_time;
        int match = fabs(sequential_result - parallel_result)
                    <= 1e-9 * fmax(1.0, fabs(sequential_result));

        printf("%-12ld %-16.6f %-16.6f %-16.4f %s\n",
               p, sequential_time, parallel_time, speedup,
               match ? "MATCH" : "MISMATCH");

        if (!match) {
            fprintf(stderr, "Results differ for P=%ld\n", p);
            return EXIT_FAILURE;
        }
    }

    return EXIT_SUCCESS;
}