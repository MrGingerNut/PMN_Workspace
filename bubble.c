#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

#define A_SIZE 20

void swap(int* x, int* y);
void printa(int* A, size_t size);
void bubblesort(int* A, size_t size);
void pbubblesort(int* A, size_t size);

int main(int argc, char const *argv[])
{
	int A1[A_SIZE];
	int A2[A_SIZE];

	if(argc > 1) omp_set_num_threads(atoi(argv[1]));
	else omp_set_num_threads(4);

	// Inicializar A con valores aleatorios
	srand(69);
	for(int i = 0; i < A_SIZE; ++i)
		A1[i] = A2[i] = 1 + rand() % 1000;

	printf("Arreglo original\n");
	printa(A1, A_SIZE);

	bubblesort(A1, A_SIZE);
	pbubblesort(A2, A_SIZE);

	printf("Arreglo ordenado secuencial\n");
	printa(A1, A_SIZE);

	printf("Arreglo ordenado paralelo\n");
	printa(A2, A_SIZE);
}

void pbubblesort(int* A, size_t size){
	#pragma omp parallel for
	for(size_t i = 0; i < size; ++i)
		for(size_t j = 0; j < size-1; ++j)
			if(A[j] > A[j+1]) swap(&A[j], &A[j+1]);
}

void bubblesort(int* A, size_t size){
	for(size_t i = 0; i < size; ++i)
		for(size_t j = 0; j < size-1; ++j)
			if(A[j] > A[j+1]) swap(&A[j], &A[j+1]);

}

void swap(int* x, int* y){
	int tmp = *x;
	*x = *y;
	*y = tmp;
}

void printa(int* A, size_t size)
{
	printf("  A:");
	for(int i = 0; i < size; ++i)
		printf(" %d", A[i]);
	printf("\n");
}
