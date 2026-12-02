#include <stdio.h>
#include <mpi.h>

int main(int argc, char *argv[]) {
    int rank, size;

    MPI_Init(&argc, &argv);

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (rank == 0) {
        int received_count = 0;

        for (int i = 0; i < size - 1; i++) {
            int received_value;
            MPI_Status status;

            MPI_Recv(
                &received_value,
                1,
                MPI_INT,
                MPI_ANY_SOURCE,
                0,
                MPI_COMM_WORLD,
                &status
            );

            printf("Process 0 received value %d from process %d\n",
                   received_value, status.MPI_SOURCE);

            received_count++;
        }

        printf("Collection completed. Total messages received: %d\n",
               received_count);
    }
    else {
        int value = rank * 2 + 1;

        MPI_Send(
            &value,
            1,
            MPI_INT,
            0,
            0,
            MPI_COMM_WORLD
        );
    }

    MPI_Finalize();

    return 0;
}
