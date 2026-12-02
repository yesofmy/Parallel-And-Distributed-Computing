#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <omp.h>

#define HELLO_RUNS 4
#define FILL_RUNS 3

void hello_parallel(void) {
    #pragma omp parallel
    {
        int thread_id = omp_get_thread_num();
        int thread_count = omp_get_num_threads();

        printf("Hello from thread %d of %d\n",
               thread_id, thread_count);
    }
}

void sequential_fill(double *arr, int n) {
    for (int i = 0; i < n; i++) {
        arr[i] = sin(i % 7)
               + (double)i / (i + 1)
               + tan(i % 5);
    }
}

void parallel_fill(double *arr, int n) {
    #pragma omp parallel for
    for (int i = 0; i < n; i++) {
        arr[i] = sin(i % 7)
               + (double)i / (i + 1)
               + tan(i % 5);
    }
}

int count_mismatches(const double *a, const double *b, int n) {
    int mismatches = 0;

    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) {
            mismatches++;
        }
    }

    return mismatches;
}

double average(const double *times, int count) {
    double sum = 0.0;

    for (int i = 0; i < count; i++) {
        sum += times[i];
    }

    return sum / count;
}

int main(void) {
    const int N = 10000000;

    double *arr_seq = malloc((size_t)N * sizeof(double));
    double *arr_par = malloc((size_t)N * sizeof(double));

    if (arr_seq == NULL || arr_par == NULL) {
        fprintf(stderr, "Error: memory allocation failed.\n");
        free(arr_seq);
        free(arr_par);
        return EXIT_FAILURE;
    }

    
    printf("=== Hello parallel ===\n");

    int hello_threads[HELLO_RUNS] = {1, 2, 4, 4};

    for (int r = 0; r < HELLO_RUNS; r++) {
        omp_set_num_threads(hello_threads[r]);

        printf("\nRun %d, requested threads: %d\n",
               r + 1, hello_threads[r]);

        hello_parallel();
    }


    double seq_times[FILL_RUNS];

    printf("\n=== Sequential filling ===\n");

    for (int r = 0; r < FILL_RUNS; r++) {
        double start = omp_get_wtime();

        sequential_fill(arr_seq, N);

        double end = omp_get_wtime();
        seq_times[r] = (end - start) * 1000.0;

        printf("Run %d: %.3f ms\n",
               r + 1, seq_times[r]);
    }

    double seq_avg = average(seq_times, FILL_RUNS);


    int thread_counts[] = {1, 2, 4};
    const int variants = 3;
    double par_times[3][FILL_RUNS];
    double par_avg[3];

    printf("\n=== Parallel filling ===\n");

    for (int t = 0; t < variants; t++) {
        int threads = thread_counts[t];
        omp_set_num_threads(threads);

        printf("\nOpenMP, %d thread(s):\n", threads);

        for (int r = 0; r < FILL_RUNS; r++) {
            double start = omp_get_wtime();

            parallel_fill(arr_par, N);

            double end = omp_get_wtime();
            par_times[t][r] = (end - start) * 1000.0;

            printf("Run %d: %.3f ms\n",
                   r + 1, par_times[t][r]);
        }

        par_avg[t] = average(par_times[t], FILL_RUNS);
    }

    int mismatches = count_mismatches(arr_seq, arr_par, N);

    printf("\n=== Array verification ===\n");
    printf("Number of elements: %d\n", N);
    printf("Mismatched elements: %d\n", mismatches);

    if (mismatches == 0) {
        printf("Result: arrays are identical.\n");
    } else {
        printf("Result: arrays differ.\n");
    }

    printf("\n=== Summary ===\n");
    printf("%-18s %10s %10s %10s %12s %12s\n",
           "Variant", "Run 1 ms", "Run 2 ms",
           "Run 3 ms", "Average ms", "Speedup");

    printf("%-18s %10.3f %10.3f %10.3f %12.3f %12s\n",
           "Sequential",
           seq_times[0], seq_times[1], seq_times[2],
           seq_avg, "-");

    for (int t = 0; t < variants; t++) {
        char label[32];

        snprintf(label, sizeof(label), "OpenMP, %d thread(s)",
                 thread_counts[t]);

        printf("%-18s %10.3f %10.3f %10.3f %12.3f %12.3f\n",
               label,
               par_times[t][0],
               par_times[t][1],
               par_times[t][2],
               par_avg[t],
               seq_avg / par_avg[t]);
    }

    free(arr_seq);
    free(arr_par);

    return EXIT_SUCCESS;
}
