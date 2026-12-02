#include <math.h>
#include <omp.h>
#include <stdio.h>

#define N 100000000LL
#define THREADS 4
#define DEMO_N 32
#define DEMO_STEPS 1000000

#define RUNS 3

double calculate_demo_part(int interval) {
    double step = 1.0 / ((long long)DEMO_N * DEMO_STEPS);
    double sum = 0.0;
    long long first = (long long)interval * DEMO_STEPS;

    for (int j = 0; j < DEMO_STEPS; ++j) {
        double x = (first + j + 0.5) * step;
        sum += 1.0 / (1.0 + x * x);
    }

    return 4.0 * step * sum;
}

void print_distribution(
    const char *name,
    const int owners[],
    const double parts[]
) {
    printf("\n%s\n", name);

    for (int thread = 0; thread < THREADS; ++thread) {
        printf("Thread %d:", thread);

        for (int i = 0; i < DEMO_N; ++i) {
            if (owners[i] == thread) {
                printf(" %d", i);
            }
        }

        printf("\n");
    }

    double pi = 0.0;

    for (int i = 0; i < DEMO_N; ++i) {
        pi += parts[i];
    }

    printf("Demo pi: %.15f\n", pi);
}

void show_distribution(int chunk) {
    int owners[DEMO_N];
    double parts[DEMO_N];
    char name[64];

#pragma omp parallel for num_threads(THREADS) schedule(static)
    for (int i = 0; i < DEMO_N; ++i) {
        owners[i] = omp_get_thread_num();
        parts[i] = calculate_demo_part(i);
    }

    print_distribution("schedule(static)", owners, parts);

#pragma omp parallel for num_threads(THREADS) schedule(static, chunk)
    for (int i = 0; i < DEMO_N; ++i) {
        owners[i] = omp_get_thread_num();
        parts[i] = calculate_demo_part(i);
    }

    snprintf(name, sizeof(name), "schedule(static, %d)", chunk);
    print_distribution(name, owners, parts);

#pragma omp parallel for num_threads(THREADS) schedule(dynamic, chunk)
    for (int i = 0; i < DEMO_N; ++i) {
        owners[i] = omp_get_thread_num();
        parts[i] = calculate_demo_part(i);
    }

    snprintf(name, sizeof(name), "schedule(dynamic, %d)", chunk);
    print_distribution(name, owners, parts);

#pragma omp parallel for num_threads(THREADS) schedule(guided, chunk)
    for (int i = 0; i < DEMO_N; ++i) {
        owners[i] = omp_get_thread_num();
        parts[i] = calculate_demo_part(i);
    }

    snprintf(name, sizeof(name), "schedule(guided, %d)", chunk);
    print_distribution(name, owners, parts);
}

double pi_sequential(long long n) {
    double sum = 0.0;
    double step = 1.0 / (double)n;

    for (long long i = 0; i < n; ++i) {
        double x = ((double)i + 0.5) * step;
        sum += 1.0 / (1.0 + x * x);
    }

    return 4.0 * step * sum;
}

double pi_static_default(long long n, int chunk) {
    (void)chunk;

    double sum = 0.0;
    double step = 1.0 / (double)n;

#pragma omp parallel for num_threads(THREADS) schedule(static) reduction(+:sum)
    for (long long i = 0; i < n; ++i) {
        double x = ((double)i + 0.5) * step;
        sum += 1.0 / (1.0 + x * x);
    }

    return 4.0 * step * sum;
}

double pi_static(long long n, int chunk) {
    double sum = 0.0;
    double step = 1.0 / (double)n;

#pragma omp parallel for num_threads(THREADS) schedule(static, chunk) reduction(+:sum)
    for (long long i = 0; i < n; ++i) {
        double x = ((double)i + 0.5) * step;
        sum += 1.0 / (1.0 + x * x);
    }

    return 4.0 * step * sum;
}

double pi_dynamic(long long n, int chunk) {
    double sum = 0.0;
    double step = 1.0 / (double)n;

#pragma omp parallel for num_threads(THREADS) schedule(dynamic, chunk) reduction(+:sum)
    for (long long i = 0; i < n; ++i) {
        double x = ((double)i + 0.5) * step;
        sum += 1.0 / (1.0 + x * x);
    }

    return 4.0 * step * sum;
}

double pi_guided(long long n, int chunk) {
    double sum = 0.0;
    double step = 1.0 / (double)n;

#pragma omp parallel for num_threads(THREADS) schedule(guided, chunk) reduction(+:sum)
    for (long long i = 0; i < n; ++i) {
        double x = ((double)i + 0.5) * step;
        sum += 1.0 / (1.0 + x * x);
    }

    return 4.0 * step * sum;
}

typedef double (*PiFunction)(long long, int);

void benchmark(const char *name, PiFunction function, long long n, int chunk) {
    double total_time = 0.0;
    double last_pi = 0.0;

    printf("\n%s", name);

    if (chunk > 0) {
        printf(" (chunk = %d)", chunk);
    }

    printf("\n");

    for (int run = 1; run <= RUNS; ++run) {
        double start = omp_get_wtime();

        last_pi = function(n, chunk);

        double elapsed = omp_get_wtime() - start;
        total_time += elapsed;

        printf("Run %d: pi = %.15f, time = %.6f s\n",
               run, last_pi, elapsed);
    }

    printf("Average time: %.6f s\n", total_time / RUNS);
}

double sequential_wrapper(long long n, int chunk) {
    (void)chunk;
    return pi_sequential(n);
}

int main(void) {
    omp_set_dynamic(0);

    int actual_threads = 0;

#pragma omp parallel num_threads(THREADS)
    {
#pragma omp single
        actual_threads = omp_get_num_threads();
    }

    if (actual_threads != THREADS) {
        fprintf(stderr, "Expected %d threads, got %d.\n",
                THREADS, actual_threads);
        return 1;
    }

    printf("OpenMP scheduling laboratory\n");
    printf("Threads: %d\n", THREADS);
    printf("N: %lld\n", N);

    show_distribution(2);
    show_distribution(4);

    printf("\n========== PI BENCHMARKS ==========\n");

    benchmark("pi_sequential", sequential_wrapper, N, 0);
    benchmark("pi_static_default", pi_static_default, N, 0);

    int chunks[] = {1, 16, 1000};

    for (int i = 0; i < 3; ++i) {
        int chunk = chunks[i];
        benchmark("pi_static", pi_static, N, chunk);
    }

    for (int i = 0; i < 3; ++i) {
        int chunk = chunks[i];
        benchmark("pi_dynamic", pi_dynamic, N, chunk);
    }

    for (int i = 0; i < 3; ++i) {
        int chunk = chunks[i];
        benchmark("pi_guided", pi_guided, N, chunk);
    }

    printf("\nExpected pi: %.15f\n", 3.141592653589793);

    return 0;
}