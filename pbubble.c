/* ** *****************************************************
* parallel_for.c
*
* Author: Mauricio Matamoros
* Date:   2022.02.01
*
* Example of parallel execution of a for clause using OpenMP
*
* ** *****************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

#define A_SIZE 25

void swap(int *x, int *y);
void bubble_sort(int* A, size_t A_size);
void pbubble_sort(int* A, size_t A_size);
void print_array(int* A, size_t A_size);

int main(int argc, char** argv){
	int A1[A_SIZE], A2[A_SIZE];

	if(argc > 1) omp_set_num_threads(atoi(argv[1]));
	else omp_set_num_threads(4);

	// Generate A1 and A2
	for(size_t i = 0; i < A_SIZE; ++i)
		A1[i] = A2[i] = 1 + rand() % 1000;

	printf("Original Array A\n");
	print_array(A1, A_SIZE);
	bubble_sort(A1, A_SIZE);
	pbubble_sort(A2, A_SIZE);

	printf("A sorted linearly\n");
	print_array(A1, A_SIZE);

	printf("A sorted in parallel\n");
	print_array(A2, A_SIZE);

}

void pbubble_sort(int* A, size_t A_size){
	#pragma omp parallel for
	for(size_t i = 0; i < A_size; ++i)
		for(size_t j = 0; j < A_size-1; ++j)
			if(A[j] > A[j+1]) swap(&A[j], &A[j+1]);
}

void bubble_sort(int* A, size_t A_size){
	int flag = 1;
	while(flag){
		flag = 0;
		for(size_t j = 0; j < A_size-1; ++j){
			if(A[j] > A[j+1]){
				swap(&A[j], &A[j+1]);
				flag = 1;
			}
		}
	}
}

void print_array(int* A, size_t A_size){
	printf("  A:");
	for(size_t i = 0; i < A_size; ++i)
		printf(" %d", A[i]);
	printf("\n");
}


void swap(int *x, int *y){
	int tmp = *x;
	*x = *y;
	*y = tmp;
}


