#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>

float* init_rand(int32_t num_elements) {
	float* rand_nums = (float*)malloc(num_elements * sizeof(float));
	if (rand_nums == NULL) {
		fprintf(stderr, "init_rand memory allocatio failed");
		exit(EXIT_FAILURE);
	}
	srand(time(NULL));
	for (int32_t i = 0; i < num_elements; i++) {
		rand_nums[i] = rand() / (float)RAND_MAX;
	}

	return rand_nums;
}
//bug fix: if accumulated sum reaches 16777216.0f in float datatype, incrementing float number by 1 will be equal to 16777216 again and it will be stuck
//here i've partition nums array to two almost equal length 
//change memory access patern for better cpu locality and memory coherency
// [1, 2,...]
//+ | /
// [3,        ]
float mean(float* nums, int32_t num_elements) {
	int partition = num_elements;
	while (partition > 1) {
		//if partition is odd we add it to first index 0 of num_elements array to be not left out
		if (partition % 2 == 1) {
			nums[0] += nums[partition - 1];
			partition -= 1;
		}
		for (int32_t i = 0; i < partition; i+=2) {
			nums[i/2] = nums[i] + nums[i+1];
		}
		partition /= 2;
	}
	return nums[0] / num_elements;
}

int main(int argc, char** argv) {
	if (argc != 2) {
		printf("usage: nums_per_proc\n");
		exit(EXIT_FAILURE);
	}
	int elements_per_proc = atoi(argv[1]);
	MPI_Init(NULL, NULL);

	int32_t root = 0;
	int32_t world_size;
	MPI_Comm_size(MPI_COMM_WORLD, &world_size);
	int32_t rank;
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