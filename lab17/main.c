#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>
#include <omp.h>

int main(int argc, char *argv[]) {
    int rank, size;
    int provided;

    int N = 0;
    int start, end;
    int local_N;

    double h;
    double local_sum = 0.0;
    double global_sum = 0.0;

    MPI_Init_thread(
        &argc,
        &argv,
        MPI_THREAD_FUNNELED,
        &provided
    );

    if (provided < MPI_THREAD_FUNNELED) {
        if (provided == MPI_THREAD_SINGLE ||
            provided == MPI_THREAD_FUNNELED) {
            fprintf(stderr, "Insufficient MPI thread support\n");
        }
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    printf("Process %d: OpenMP max threads = %d\n",
       rank, omp_get_max_threads());

    if (rank == 0) {
        N = 10000000;
    }

    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);

    h = 1.0 / N;

    int base = N / size;
    int remainder = N % size;

    local_N = base + (rank < remainder ? 1 : 0);

    start = rank * base + (rank < remainder ? rank : remainder);
    end = start + local_N;

    printf("Process %d: start = %d, end = %d, "
           "iterations = %d\n",
           rank, start, end, local_N);

    #pragma omp parallel for reduction(+:local_sum)
    for (int i = start; i < end; i++) {
        double x = (i + 0.5) * h;

        local_sum += 4.0 / (1.0 + x * x);
    }

    local_sum *= h;

    printf("Process %d: local sum = %.15f\n",
           rank, local_sum);

    MPI_Reduce(
        &local_sum,
        &global_sum,
        1,
        MPI_DOUBLE,
        MPI_SUM,
        0,
        MPI_COMM_WORLD
    );

    if (rank == 0) {
        double pi = acos(-1.0);

        printf("\nCalculated PI = %.15f\n", global_sum);
        printf("Actual PI     = %.15f\n", pi);
        printf("Error         = %.15e\n",
               fabs(global_sum - pi));
    }

    MPI_Finalize();

    return 0;
}
