#include "ml_thread.h"
#include <stdio.h>
#include <stdlib.h>

void* producer(void* arg) {
    int num_workers = *(int*)arg;
    /**
    * TODO: Producer thread logic.
    * * The producer is responsible for:
    * 1. Opening the image and label binary files.
    * 2. Reading image data and labels into InferenceTask structures.
    * 3. Safely adding tasks to the shared circular buffer (handling full buffer).
    * 4. Sending a termination signal to each worker thread.
    * * Please refer to the Lab Writeup for details on circular buffer management 
    * and thread synchronization using mutex/condition variables.
    */

    // --- YOUR CODE STARTS HERE ---

    // Open binary data files
    FILE* img_file = fopen("data/images.bin", "rb");
    if (img_file == NULL) {
        perror("Failed to open images.bin");
        pthread_exit(NULL);
    }

    FILE* lbl_file = fopen("data/labels.bin", "rb");
    if (lbl_file == NULL) {
        perror("Failed to open labels.bin");
        fclose(img_file);
        pthread_exit(NULL);
    }

    // Read each image and label, create tasks, and push to shared buffer
    for (int i = 0; i < TOTAL_IMAGES; i++) {
        InferenceTask task;
        task.image_id = i;
        task.is_last = 0;

        // Read 784 float32 pixel values for this image
        fread(task.pixels, sizeof(float), IMG_SIZE, img_file);

        // Read label (stored as a single unsigned byte in the binary file)
        unsigned char label_byte;
        fread(&label_byte, sizeof(unsigned char), 1, lbl_file);
        task.label = (int)label_byte;

        // Store ground truth for accuracy verification
        ground_truth[i] = task.label;

        // --- Critical section: add task to circular buffer ---
        pthread_mutex_lock(&mutex);

        // [Extra Credit] Wait while buffer is full
        while (count == BUFFER_SIZE) {
            pthread_cond_wait(&not_full, &mutex);
        }

        // Push task into queue at tail position
        queue[tail] = task;
        tail = (tail + 1) % BUFFER_SIZE;
        count++;

        // Signal consumers that the buffer is no longer empty
        pthread_cond_signal(&not_empty);

        pthread_mutex_unlock(&mutex);
    }

    // Send one poison pill per worker thread to signal termination
    for (int i = 0; i < num_workers; i++) {
        InferenceTask poison;
        poison.is_last = 1;
        poison.image_id = -1;
        poison.label = -1;

        pthread_mutex_lock(&mutex);

        // [Extra Credit] Wait while buffer is full
        while (count == BUFFER_SIZE) {
            pthread_cond_wait(&not_full, &mutex);
        }

        queue[tail] = poison;
        tail = (tail + 1) % BUFFER_SIZE;
        count++;

        pthread_cond_signal(&not_empty);
        pthread_mutex_unlock(&mutex);
    }

    fclose(img_file);
    fclose(lbl_file);

    // --- YOUR CODE ENDS HERE ---


    return NULL;
}
