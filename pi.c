#include <stdint.h>
#include <stdio.h>
#include <omp.h>
#include <stddef.h>

double sequential_pi(size_t n);

int main (int argc, char** argv) {
    size_t n = 10e6;
    double pi;
    pi = sequential_pi(n);
    printf("pi = %0.8f\n", pi);
    return 0;
}

double sequential_pi(size_t n){
    double x, sum=0.0, dx=1.0/n;
    
    for(size_t i = 0; i < n; i++){
        x = dx * i;
        sum += 4.0/(1.0 + x * x);
    }
    return sum * dx;
}
