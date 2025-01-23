MPICC = mpicc
all:
	$(MPICC) main.c -o MPI_reduce
clean:
	rm -f MPI_reduce