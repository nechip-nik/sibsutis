#include <iostream>
#include <vector>
#include <chrono>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <cblas.h>

using namespace std;

void matmul_naive(const vector<double>& A, const vector<double>& B, vector<double>& C, int N) {
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            double sum = 0.0;
            for (int k = 0; k < N; ++k) {
                sum += A[i * N + k] * B[k * N + j];
            }
            C[i * N + j] = sum;
        }
    }
}

double get_median(vector<double> v) {
    sort(v.begin(), v.end());
    int n = v.size();
    if (n % 2 == 0) return 0.5 * (v[n/2 - 1] + v[n/2]);
    return v[n/2];
}

double get_stddev(const vector<double>& v) {
    double m = accumulate(v.begin(), v.end(), 0.0) / v.size();
    double s = 0.0;
    for (double x : v) s += (x - m) * (x - m);
    return sqrt(s / v.size());
}

int main() {
    openblas_set_num_threads(1);

    vector<int> sizes = {256, 512, 1024};
    
    cout << left << setw(8) << "N" 
         << setw(14) << "t_naive" << setw(14) << "t_blas" 
         << setw(12) << "GFLOPs_naive" << setw(12) << "GFLOPs_blas" 
         << setw(12) << "Speedup" << setw(14) << "abs_err" << "\n";
    cout << string(86, '-') << "\n";

    for (int N : sizes) {
        vector<double> A(N * N), B(N * N), C_naive(N * N), C_blas(N * N);
        
        srand(42);
        for (int i = 0; i < N * N; ++i) {
            A[i] = (rand() % 100) / 10.0;
            B[i] = (rand() % 100) / 10.0;
        }

        matmul_naive(A, B, C_naive, N);
        cblas_dgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans, 
                    N, N, N, 1.0, A.data(), N, B.data(), N, 0.0, C_blas.data(), N);

        vector<double> t_naive_runs;
        for (int r = 0; r < 5; ++r) {
            auto start = chrono::high_resolution_clock::now();
            matmul_naive(A, B, C_naive, N);
            auto end = chrono::high_resolution_clock::now();
            t_naive_runs.push_back(chrono::duration<double>(end - start).count());
        }

        vector<double> t_blas_runs;
        for (int r = 0; r < 5; ++r) {
            auto start = chrono::high_resolution_clock::now();
            cblas_dgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans, 
                        N, N, N, 1.0, A.data(), N, B.data(), N, 0.0, C_blas.data(), N);
            auto end = chrono::high_resolution_clock::now();
            t_blas_runs.push_back(chrono::duration<double>(end - start).count());
        }

        double t_naive = get_median(t_naive_runs);
        double t_blas  = get_median(t_blas_runs);
        double std_naive = get_stddev(t_naive_runs);
        double std_blas  = get_stddev(t_blas_runs);

        double gflops_naive = (2.0 * N * N * N) / (t_naive * 1e9);
        double gflops_blas  = (2.0 * N * N * N) / (t_blas  * 1e9);

        double max_err = 0.0;
        for (int i = 0; i < N * N; ++i) {
            max_err = max(max_err, abs(C_naive[i] - C_blas[i]));
        }

        cout << left << setw(8) << N 
             << setw(14) << fixed << setprecision(6) << t_naive
             << setw(14) << fixed << setprecision(6) << t_blas
             << setw(12) << fixed << setprecision(2) << gflops_naive
             << setw(12) << fixed << setprecision(2) << gflops_blas
             << setw(12) << fixed << setprecision(2) << (t_naive / t_blas)
             << setw(14) << scientific << setprecision(3) << max_err << "\n";
             
        cout << "  stddev: naive=" << std_naive << ", blas=" << std_blas << "\n";
    }
    return 0;
}