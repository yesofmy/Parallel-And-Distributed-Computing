#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <string.h>
#include <math.h>

#if !defined(__aarch64__)
#include <xmmintrin.h>
#endif

#define N 4
#define COLUMNS 4096
#define ROWS 4096

float *image;
float *filter;
float *result;

float *generate(size_t element_count);
double get_time_in_milliseconds(void);
void apply_scalar(int start_row, int row_count);
void apply_simd(int start_row, int row_count);
void *process_first_half(void *argument);
void *process_second_half(void *argument);
void apply_hybrid(void);
int verify_result(size_t element_count);

int main(void) {
    srand((unsigned int)time(NULL));
    const size_t element_count = (size_t)ROWS * COLUMNS * N;
    const size_t buffer_size = element_count * sizeof(float);

    image = generate(element_count);
    filter = generate(element_count);
    result = malloc(buffer_size);

    if (image == NULL || filter == NULL || result == NULL) {
        fprintf(stderr, "Error: memory allocation failed.\n");
        free(image);
        free(filter);
        free(result);
        return EXIT_FAILURE;
    }

    printf("Image size: %d x %d pixels (%zu float elements)\n",
           ROWS, COLUMNS, element_count);

    memset(result, 0, buffer_size);
    double start = get_time_in_milliseconds();
    apply_scalar(0, ROWS);
    double scalar_time = get_time_in_milliseconds() - start;
    printf("Scalar processing: %.3f ms | %s\n", scalar_time,
           verify_result(element_count) ? "PASS" : "FAIL");

    memset(result, 0, buffer_size);
    start = get_time_in_milliseconds();
    apply_simd(0, ROWS);
    double simd_time = get_time_in_milliseconds() - start;
    printf("SIMD processing: %.3f ms | %s\n", simd_time,
           verify_result(element_count) ? "PASS" : "FAIL");

    memset(result, 0, buffer_size);
    start = get_time_in_milliseconds();
    apply_hybrid();
    double hybrid_time = get_time_in_milliseconds() - start;
    printf("SIMD + two threads: %.3f ms | %s\n", hybrid_time,
           verify_result(element_count) ? "PASS" : "FAIL");

    if (simd_time > 0.0 && hybrid_time > 0.0) {
        printf("SIMD speedup over scalar: %.3fx\n", scalar_time / simd_time);
        printf("Hybrid speedup over SIMD: %.3fx\n", simd_time / hybrid_time);
        printf("Hybrid speedup over scalar: %.3fx\n", scalar_time / hybrid_time);
    }

    free(image);
    free(filter);
    free(result);
    return EXIT_SUCCESS;
}

float *generate(size_t element_count) {
    float *values = malloc(element_count * sizeof(*values));
    if (values == NULL) return NULL;

    for (size_t i = 0; i < element_count; ++i) {
        values[i] = (float)((double)rand() / RAND_MAX);
    }
    return values;
}

double get_time_in_milliseconds(void) {
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return (double)now.tv_sec * 1000.0
         + (double)now.tv_nsec / 1000000.0;
}

void apply_scalar(int start_row, int row_count) {
    const size_t start = (size_t)start_row * COLUMNS * N;
    const size_t end = (size_t)(start_row + row_count) * COLUMNS * N;

    for (size_t i = start; i < end; ++i) {
        result[i] = image[i] + filter[i];
    }
}

void apply_simd(int start_row, int row_count) {
    const size_t start = (size_t)start_row * COLUMNS * N;
    const size_t end = (size_t)(start_row + row_count) * COLUMNS * N;

#if !defined(__aarch64__)
    size_t i = start;
    for (; i + 4 <= end; i += 4) {
        __m128 a = _mm_loadu_ps(image + i);
        __m128 b = _mm_loadu_ps(filter + i);
        __m128 sum = _mm_add_ps(a, b);
        _mm_storeu_ps(result + i, sum);
    }
    for (; i < end; ++i) {
        result[i] = image[i] + filter[i];
    }
#else

    for (size_t i = start; i < end; ++i) {
        result[i] = image[i] + filter[i];
    }
#endif
}

void *process_first_half(void *argument) {
    (void)argument;
    apply_simd(0, ROWS / 2);
    return NULL;
}

void *process_second_half(void *argument) {
    (void)argument;
    apply_simd(ROWS / 2, ROWS - ROWS / 2);
    return NULL;
}

void apply_hybrid(void) {
    pthread_t first, second;
    int rc = pthread_create(&first, NULL, process_first_half, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_create(first) failed: %d\n", rc);
        exit(EXIT_FAILURE);
    }

    rc = pthread_create(&second, NULL, process_second_half, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_create(second) failed: %d\n", rc);
        pthread_join(first, NULL);
        exit(EXIT_FAILURE);
    }

    rc = pthread_join(first, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_join(first) failed: %d\n", rc);
        exit(EXIT_FAILURE);
    }

    rc = pthread_join(second, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_join(second) failed: %d\n", rc);
        exit(EXIT_FAILURE);
    }
}

int verify_result(size_t element_count) {
    for (size_t i = 0; i < element_count; ++i) {
        if (fabsf(result[i] - (image[i] + filter[i])) > 1e-6f) {
            return 0;
        }
    }
    return 1;
}
