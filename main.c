#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>

float* init_rand(int num_elements) {
	float* rand_nums = (float*)malloc(num_elements * sizeof(float));
	if (rand_nums == NULL) {
		fprintf(stderr, "init_rand memory allocatio failed");
		exit(EXIT_FAILURE);
	}
	srand(time(NULL));
	for (int i = 0; i < num_elements; i++) {
		rand_nums[i] = rand() / (float)RAND_MAX;
	}

	return rand_nums;
}
//Kahan summation algorithm
// this algorithm prevents floating point being stuck at 16777216.0f
float mean(float* nums, int num_elements) {
	float sum = 0.f;
	float c = 0.f, y, t;
	for(int i = 0; i < num_elements; i++){
		y = nums[i] - c;
		t = sum + y; 
		c = (t - sum) - y;
		sum = t;
	}
	return sum / num_elements;
}

int main(int argc, char** argv) {
	if (argc != 2) {
		printf("usage: nums_per_proc\n");
		exit(EXIT_FAILURE);
	}
	int elements_per_proc = atoi(argv[1]);
	MPI_Init(NULL, NULL);

	int root = 0;
	int world_size;
	MPI_Comm_size(MPI_COMM_WORLD, &world_size);
	int rank;
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);

	float* nums_per_proc = init_rand(elements_per_proc);
	float mean_per_proc = mean(nums_per_proc, elements_per_proc);
	
	float sum_means;
	MPI_Reduce(&mean_per_proc, &sum_means, 1, MPI_FLOAT, MPI_SUM, root, MPI_COMM_WORLD);

	if (rank == root) {
		printf("mean of %d elements using %d processors is %.12f\n", world_size * elements_per_proc, world_size, sum_means / world_size);
	}

	free(nums_per_proc);
	MPI_Finalize();

	return 0;
}