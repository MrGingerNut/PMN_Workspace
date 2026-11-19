#include <stdint.h>
#include <stdio.h>
#include <omp.h>
#include <stddef.h>
#include <pthread.h>
#include <stdlib.h>

#define NUM_THREADS 8
#define NUM_ITER 1e6

double sequential_pi(size_t n);
double parallel_pi(size_t n);
void* parallel_pi_work(void* arg);

int main (int argc, char** argv) {
    size_t n = 100e6;
    double pi;
    pi = parallel_pi(n);
    printf("pi = %0.8f\n", pi);
    return 0;
}

double sequential_pi(size_t n){
    double x, sum=0.0, dx=1.0/n;
    
    #pragma omp parallel for reduction(+:sum) private(x)
    for(size_t i = 0; i < n; i++){
        x = dx * i;
        sum += 4.0/(1.0 + x * x);
    }
    return sum * dx;
}

double parallel_pi(size_t n){
    double pi = 0, *retval;
    pthread_t threads[NUM_THREADS];
    for(size_t i = 0; i < NUM_THREADS; i++){
        pthread_create(&threads[i], NULL, parallel_pi_work, (void*)i);
    }
    for(size_t i = 0; i < NUM_THREADS; i++){
        pthread_join(threads[i], (void**)&(retval));
        pi += *retval;
        free(retval);
    }
    return pi;
}

void* parallel_pi_work(void* arg){
    double x;
    double sum =0;
    double dx = 1.0/NUM_ITER;
    size_t min = (size_t)arg * (NUM_ITER/NUM_THREADS);
    size_t max = ((size_t)arg + 1) * (NUM_ITER/NUM_THREADS);

    for(size_t i = min; i < max; i++){
        x = dx * i;
        sum += 4.0/(1.0 + x * x);
    }
    double* retval = malloc(sizeof(double));
    *retval = sum * dx;
    return (void*)retval;
}