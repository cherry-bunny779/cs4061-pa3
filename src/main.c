#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "ml_thread.h"

InferenceTask queue[BUFFER_SIZE];
int head = 0, tail = 0, count = 0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;

float weights[IMG_SIZE][NUM_CLASSES];
int predictions[TOTAL_IMAGES];
int ground_truth[TOTAL_IMAGES];

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("Usage: %s <num_workers>\n", argv[0]);
        return 1;
    }

    printf("Buffer Size: %d\n", BUFFER_SIZE);
    printf("Worker Threads: %s\n", argv[1]);


    /* * TODO: 
     * 1. Initialize resources and load data files.
     * 2. Create producer and consumer threads.
     * 3. Implement thread joining and timing.
     * * Please refer to the Lab Writeup for detailed implementation requirements.
     */

    // --- YOUR CODE STARTS HERE ---

    int num_workers = atoi(argv[1]);

    // Load pre-trained weights from binary file
    FILE* wf = fopen("data/weights.bin", "rb");
    if (wf == NULL) {
        perror("Failed to open weights.bin");
        return 1;
    }
    fread(weights, sizeof(float), IMG_SIZE * NUM_CLASSES, wf);
    fclose(wf);

    // Declare timing structs and thread handles
    struct timespec start, end;
    pthread_t prod_thread;
    pthread_t* workers = malloc(num_workers * sizeof(pthread_t));

    // Record start time
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Create producer thread (pass num_workers so it knows how many poison pills to send)
    pthread_create(&prod_thread, NULL, producer, &num_workers);

    // Create consumer (worker) threads
    for (int i = 0; i < num_workers; i++) {
        pthread_create(&workers[i], NULL, consumer, NULL);
    }

    // Join producer thread
    pthread_join(prod_thread, NULL);

    // Join all consumer threads
    for (int i = 0; i < num_workers; i++) {
        pthread_join(workers[i], NULL);
    }

    // Record end time
    clock_gettime(CLOCK_MONOTONIC, &end);

    // --- YOUR CODE ENDS HERE ---



    /* * =========================================================================
     * DO NOT MODIFY THE CODE BELOW THIS LINE
     * =========================================================================
     */

    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    // Check Output (first 20)
    printf("----- Check your results with expected_20.txt -----\n");
    for (int i = 0; i < 20; i++) {
    printf("Image %d: Prediction = %d\n", i, predictions[i]);
    }

    // Verify Results
    int correct = 0;
    for (int i = 0; i < TOTAL_IMAGES; i++) {
        if (predictions[i] == ground_truth[i]) correct++;
    }

    printf("\nAccuracy: %.2f%% (%d/%d)\n", (float)correct / TOTAL_IMAGES * 100, correct, TOTAL_IMAGES);
    printf("Execution Time: %.4f seconds\n", elapsed);

    free(workers);
    return 0;
}
