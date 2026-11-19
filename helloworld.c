#include <stdint.h>
#include <stdio.h>
#include <pthread.h>

#define NUM_THREADS 4

void* do_work(void* arg) {
    size_t thread_id = (size_t)arg;
    printf("Hello world, from thread %lu\n", (size_t)arg);
    return 0;
}

int main (int argc, char* argv){
    pthread_t threads[NUM_THREADS];
    for(size_t i = 0; i < NUM_THREADS; i++){
        pthread_create(&threads[i], NULL, do_work, (void*)i);
        printf("Hello world, from the main thread\n");
    }
    for(size_t i = 0; i < NUM_THREADS; i++){
        pthread_join(threads[i], NULL);
    }
    return 0;
}

int pthread_create(pthread_t* thread_id, const pthread_attr_t* attributes, void *(*start_routine) (void *), void *arg) {
    // Implementation of thread creation
    return 0; // Return success
}

int pthread_cancel(pthread_t thread_id) {
    // Implementation of thread cancellation
    return 0; // Return success
}

int pthread_join(pthread_t thread_id, void** retval) {
    // Implementation of thread joining
    return 0; // Return success
}