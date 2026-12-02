#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 16

int main(int argc, char *argv[]) {
    int rank, size;
    int root = 0;

    MPI_Init(&argc, &argv);

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size > N || N % size != 0) {
        if (rank == 0) {
            printf("Error: N must be divisible by the number of processes.\n");
        }

        MPI_Finalize();
        return 1;
    }

    if (rank == 0 && argc > 1) {
        char *end;
        long value = strtol(argv[1], &end, 10);

        if (*argv[1] == '\0' || *end != '\0' ||
            value < 0 || value >= size) {
            root = -1;
        } else {
            root = (int)value;
        }
    }

    MPI_Bcast(&root, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (root < 0 || root >= size) {
        if (rank == 0) {
            printf("Error: Invalid root process!\n");
        }

        MPI_Finalize();
        return 1;
    }

    int array[N];
    int local_array[N / size];

    if (rank == 0) {
        for (int i = 0; i < N; i++) {
            array[i] = i + 1;
        }

        printf("Initial array: ");

        for (int i = 0; i < N; i++) {
            printf("%d ", array[i]);
        }

        printf("\n\n");
    }

    MPI_Scatter(
        array, N / size, MPI_INT,
        local_array, N / size, MPI_INT,
        0, MPI_COMM_WORLD
    );

    int local_sum = 0;

    for (int i = 0; i < N / size; i++) {
        local_sum += local_array[i];
    }

    for (int r = 0; r < size; r++) {
        if (rank == r) {
            printf("Process %d received: ", rank);

            for (int i = 0; i < N / size; i++) {
                printf("%d ", local_array[i]);
            }

            printf("\nProcess %d local sum: %d\n\n",
                   rank, local_sum);

            fflush(stdout);
        }

        MPI_Barrier(MPI_COMM_WORLD);
    }

    int partial_sums[N];

    MPI_Gather(
        &local_sum, 1, MPI_INT,
        partial_sums, 1, MPI_INT,
        root, MPI_COMM_WORLD
    );

    if (rank == root) {
        int total_sum = 0;

        printf("Results collected by process %d:\n", root);
        printf("Partial sums: ");

        for (int i = 0; i < size; i++) {
            printf("%d ", partial_sums[i]);
            total_sum += partial_sums[i];
        }

        printf("\nTotal sum: %d\n", total_sum);
    }

    MPI_Finalize();

    return 0;
}
