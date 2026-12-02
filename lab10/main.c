#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <omp.h>

#define N 1000000LL
#define THREADS 4
#define RUNS 3

typedef double (*PiFunction)(long long, int, int *);

static inline double term(long long i, double h)
{
    double x = ((double)i + 0.5) * h;
    return 4.0 / (1.0 + x * x);
}

double pi_sequential(long long n, int requested_threads,
                     int *actual_threads)
{
    (void)requested_threads;
    *actual_threads = 1;

    double h = 1.0 / (double)n;
    double sum = 0.0;

    for (long long i = 0; i < n; i++)
        sum += term(i, h);

    return sum * h;
}


double pi_parallel_partial_sums(long long n, int requested_threads,
                                int *actual_threads)
{
    double h = 1.0 / (double)n;
    double partial[requested_threads];

    for (int i = 0; i < requested_threads; i++)
        partial[i] = 0.0;

    #pragma omp parallel num_threads(requested_threads) \
        shared(partial, actual_threads, n, h)
    {
        int tid = omp_get_thread_num();

        #pragma omp single
        *actual_threads = omp_get_num_threads();

        double local_sum = 0.0;

        #pragma omp for schedule(static)
        for (long long i = 0; i < n; i++)
            local_sum += term(i, h);

        partial[tid] = local_sum;
    }

    double sum = 0.0;

    for (int i = 0; i < *actual_threads; i++)
        sum += partial[i];

    return sum * h;
}


double pi_parallel_sync_critical(long long n, int requested_threads,
                                 int *actual_threads)
{
    double h = 1.0 / (double)n;
    double sum = 0.0;

    #pragma omp parallel num_threads(requested_threads) \
        shared(sum, actual_threads, n, h)
    {
        #pragma omp single
        *actual_threads = omp_get_num_threads();

        #pragma omp for schedule(static)
        for (long long i = 0; i < n; i++) {
            double value = term(i, h);

            #pragma omp critical
            sum += value;
        }
    }

    return sum * h;
}

double pi_parallel_sync_atomic(long long n, int requested_threads,
                               int *actual_threads)
{
    double h = 1.0 / (double)n;
    double sum = 0.0;

    #pragma omp parallel num_threads(requested_threads) \
        shared(sum, actual_threads, n, h)
    {
        #pragma omp single
        *actual_threads = omp_get_num_threads();

        #pragma omp for schedule(static)
        for (long long i = 0; i < n; i++) {
            double value = term(i, h);

            #pragma omp atomic update
            sum += value;
        }
    }

    return sum * h;
}

double pi_parallel_reduction(long long n, int requested_threads,
                             int *actual_threads)
{
    double h = 1.0 / (double)n;
    double sum = 0.0;

    #pragma omp parallel num_threads(requested_threads) \
        shared(actual_threads, n, h) reduction(+:sum)
    {
        #pragma omp single
        *actual_threads = omp_get_num_threads();

        #pragma omp for schedule(static)
        for (long long i = 0; i < n; i++)
            sum += term(i, h);
    }

    return sum * h;
}

double pi_parallel_sync_critical_optimized(
    long long n, int requested_threads, int *actual_threads)
{
    double h = 1.0 / (double)n;
    double sum = 0.0;

    #pragma omp parallel num_threads(requested_threads) \
        shared(sum, actual_threads, n, h)
    {
        #pragma omp single
        *actual_threads = omp_get_num_threads();

        double local_sum = 0.0;

        #pragma omp for schedule(static)
        for (long long i = 0; i < n; i++)
            local_sum += term(i, h);

        #pragma omp critical
        sum += local_sum;
    }

    return sum * h;
}

typedef struct {
    const char *name;
    PiFunction function;
    int parallel;
} TestCase;

int main(void)
{
    omp_set_dynamic(0);

    const double pi_reference = acos(-1.0);

    TestCase tests[] = {
        {"Sequential", pi_sequential, 0},
        {"Partial sums", pi_parallel_partial_sums, 1},
        {"Critical", pi_parallel_sync_critical, 1},
        {"Atomic", pi_parallel_sync_atomic, 1},
        {"Reduction", pi_parallel_reduction, 1},
        {"Optimized critical",
         pi_parallel_sync_critical_optimized, 1}
    };

    const int test_count = (int)(sizeof(tests) / sizeof(tests[0]));
    double average_times[6] = {0};

    printf("OpenMP: critical, atomic and reduction\n");
    printf("N = %lld, requested parallel threads = %d\n\n",
           N, THREADS);

    for (int t = 0; t < test_count; t++) {
        printf("=== %s ===\n", tests[t].name);

        for (int run = 0; run < RUNS; run++) {
            int actual_threads = 1;

            double start = omp_get_wtime();

            double pi = tests[t].function(
                N,
                tests[t].parallel ? THREADS : 1,
                &actual_threads
            );

            double elapsed = omp_get_wtime() - start;
            double error = fabs(pi - pi_reference);

            average_times[t] += elapsed;

            printf("Run %d: pi = %.15f | error = %.3e | "
                   "time = %.6f s | threads = %d\n",
                   run + 1, pi, error, elapsed, actual_threads);
        }

        average_times[t] /= RUNS;
        printf("Average time: %.6f s\n\n", average_times[t]);
    }

    printf("\n========== SUMMARY ==========\n");
    printf("%-22s %8s %8s %14s %12s\n",
           "Method", "Req.", "Actual", "Avg time (s)", "Speedup");

    for (int t = 0; t < test_count; t++) {
        int requested = tests[t].parallel ? THREADS : 1;

        int actual = requested;

        double speedup = average_times[0] / average_times[t];

        printf("%-22s %8d %8d %14.6f %12.3f\n",
               tests[t].name, requested, actual,
               average_times[t], speedup);
    }

    return 0;
}
