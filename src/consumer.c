#include "ml_thread.h"
#include <stdio.h>

void* consumer(void* arg) {
    /**
    * TODO: Consumer thread logic.
    * * Each consumer is responsible for:
    * 1. Safely retrieving a task from the shared circular buffer.
    * 2. Checking for the termination signal (is_last flag).
    * 3. Performing matrix-vector multiplication.
    * 4. Finding the predicted class.
    * 5. Storing the result in the global 'predictions' array.
    * * Refer to the Lab Writeup for synchronization details and the 
    * mathematical definition of the inference task.
    */

    // --- YOUR CODE STARTS HERE ---

    while (1) {
        // --- Critical section: retrieve task from circular buffer ---
        pthread_mutex_lock(&mutex);

        // Wait while the queue is empty
        while (count == 0) {
            pthread_cond_wait(&not_empty, &mutex);
        }

        // Pop task from queue at head position
        InferenceTask task = queue[head];
        head = (head + 1) % BUFFER_SIZE;
        count--;

        // [Extra Credit] Signal producer that buffer is no longer full
        pthread_cond_signal(&not_full);

        pthread_mutex_unlock(&mutex);

        // Check for termination signal (poison pill)
        if (task.is_last) {
            pthread_exit(NULL);
        }

        // --- Inference: Matrix-vector multiplication ---
        // Compute Y = V * W where V is (1x784) and W is (784x10)
        // Y[j] = sum over k of (pixels[k] * weights[k][j]) for j in {0..9}
        float output[NUM_CLASSES];
        for (int j = 0; j < NUM_CLASSES; j++) {
            output[j] = 0.0f;
            for (int k = 0; k < IMG_SIZE; k++) {
                output[j] += task.pixels[k] * weights[k][j];
            }
        }

        // --- Prediction: find the class with the maximum score ---
        int predicted_class = 0;
        float max_score = output[0];
        for (int j = 1; j < NUM_CLASSES; j++) {
            if (output[j] > max_score) {
                max_score = output[j];
                predicted_class = j;
            }
        }

        // Store result in the global predictions array
        predictions[task.image_id] = predicted_class;
    }

    // --- YOUR CODE ENDS HERE ---


    return NULL;
}
