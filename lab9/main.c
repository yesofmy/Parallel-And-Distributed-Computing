#include <stdio.h>
#include <math.h>
#include <omp.h>

#define N 1000000000LL
#define RUNS 3
#define MAX_THREADS 4

double pi_sequential(long long n) {
    double step = 1.0 / (double)n;
    double sum = 0.0;

    for (long long i = 0; i < n; ++i) {
        double x = ((double)i + 0.5) * step;
        sum += 4.0 / (1.0 + x * x);
    }

    return sum * step;
}

double pi_parallel(long long n, int requested_threads,
                   int *used_threads) {
    double partial_sums[MAX_THREADS] = {0.0};
    int actual_threads = 0;

    if (requested_threads < 1 ||
        requested_threads > MAX_THREADS) {
        *used_threads = 0;
        return 0.0;
    }

    double step = 1.0 / (double)n;

    #pragma omp parallel num_threads(requested_threads) \
        shared(partial_sums, actual_threads)
    {
        int thread_id = omp_get_thread_num();
        int thread_count = omp_get_num_threads();

        #pragma omp single
        {
            actual_threads = thread_count;
        }

        double local_sum = 0.0;

        for (long long i = thread_id; i < n;
             i += thread_count) {
            double x = ((double)i + 0.5) * step;
            local_sum += 4.0 / (1.0 + x * x);
        }

        partial_sums[thread_id] = local_sum;
    }

    *used_threads = actual_threads;

    double total_sum = 0.0;

    for (int i = 0; i < actual_threads; ++i) {
        total_sum += partial_sums[i];
    }

    return total_sum * step;
}

double average(const double *times, int count) {
    double sum = 0.0;

    for (int i = 0; i < count; ++i) {
        sum += times[i];
    }

    return sum / count;
}

int main(void) {
    double sequential_times[RUNS];
    double parallel_times[MAX_THREADS + 1][RUNS];

    double pi_seq = 0.0;
    double pi_par[MAX_THREADS + 1] = {0.0};
    int used_threads[MAX_THREADS + 1] = {0};

    const double pi_reference = acos(-1.0);

    printf("OpenMP: Pi calculation using midpoint rule\n");
    printf("N = %lld, RUNS = %d\n\n", N, RUNS);


    for (int run = 0; run < RUNS; ++run) {
        double start = omp_get_wtime();

        double result = pi_sequential(N);

        double end = omp_get_wtime();

        sequential_times[run] = (end - start) * 1000.0;
        pi_seq = result;
    }

    printf("Sequential calculation:\n");
    printf("Pi = %.15f\n", pi_seq);
    printf("Reference pi = %.15f\n", pi_reference);
    printf("Absolute error = %.15e\n",
           fabs(pi_seq - pi_reference));
    printf("Average time = %.3f ms\n\n",
           average(sequential_times, RUNS));


    int thread_options[] = {1, 2, 4};

    for (int k = 0; k < 3; ++k) {
        int requested = thread_options[k];

        for (int run = 0; run < RUNS; ++run) {
            double start = omp_get_wtime();

            double result = pi_parallel(
                N, requested, &used_threads[requested]);

            double end = omp_get_wtime();

            parallel_times[requested][run] =
                (end - start) * 1000.0;

            pi_par[requested] = result;
        }

        printf("OpenMP with %d requested thread(s):\n",
               requested);
        printf("Actual threads = %d\n",
               used_threads[requested]);
        printf("Pi = %.15f\n", pi_par[requested]);
        printf("Absolute error = %.15e\n",
               fabs(pi_par[requested] - pi_reference));
        printf("Average time = %.3f ms\n\n",
               average(parallel_times[requested], RUNS));
    }


    double sequential_average =
        average(sequential_times, RUNS);

    printf("PERFORMANCE RESULTS\n");
    printf("N = %lld\n\n", N);
    printf("%-20s %12s %12s %12s %14s %12s\n",
           "Variant", "Run 1 (ms)", "Run 2 (ms)",
           "Run 3 (ms)", "Average (ms)", "Speedup");

    printf("%-20s %12.3f %12.3f %12.3f %14.3f %12.3f\n",
           "Sequential",
           sequential_times[0],
           sequential_times[1],
           sequential_times[2],
           sequential_average,
           1.0);

    for (int k = 0; k < 3; ++k) {
        int threads = thread_options[k];

        double parallel_average =
            average(parallel_times[threads], RUNS);

        double speedup =
            sequential_average / parallel_average;

        char label[32];
        snprintf(label, sizeof(label), "OpenMP, %d thread(s)",
                 threads);

        printf("%-20s %12.3f %12.3f %12.3f %14.3f %12.3f\n",
               label,
               parallel_times[threads][0],
               parallel_times[threads][1],
               parallel_times[threads][2],
               parallel_average,
               speedup);
    }

    return 0;
}
