g++ -O3 -march=native -fopenmp task1.cpp -o task1 -lopenblas -llapacke
OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 ./task1

g++ -O3 -march=native -fopenmp task2.cpp -o task2 -lopenblas -llapacke
OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 ./task2

g++ -O3 -march=native -fopenmp task3.cpp -o task3 -I/usr/include/eigen3 -lopenblas
OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 ./task3