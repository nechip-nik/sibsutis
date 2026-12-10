#include <iostream>
#include <vector>
#include <chrono>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <omp.h>
#include <Eigen/Sparse>

using namespace std;
using namespace Eigen;

struct CSR {
    int n;
    long long nnz;
    vector<int> row_ptr;
    vector<int> col_idx;
    vector<double> val;
};

void spmv_csr(const CSR& A, const vector<double>& x, vector<double>& y) {
    fill(y.begin(), y.end(), 0.0);
    #pragma omp parallel for schedule(static)
    for (int i = 0; i < A.n; ++i) {
        double sum = 0.0;
        for (int j = A.row_ptr[i]; j < A.row_ptr[i + 1]; ++j) {
            sum += A.val[j] * x[A.col_idx[j]];
        }
        y[i] = sum;
    }
}

double get_median(vector<double> v) {
    sort(v.begin(), v.end());
    int n = v.size();
    if (n % 2 == 0) return 0.5 * (v[n/2 - 1] + v[n/2]);
    return v[n/2];
}

CSR generate_random_csr(int n, int nnz_per_row) {
    CSR A;
    A.n = n;
    A.nnz = (long long)n * nnz_per_row;
    A.row_ptr.resize(n + 1, 0);
    A.col_idx.resize(A.nnz);
    A.val.resize(A.nnz);
    
    srand(42);
    int idx = 0;
    for (int i = 0; i < n; ++i) {
        A.row_ptr[i] = idx;
        for (int k = 0; k < nnz_per_row; ++k) {
            A.col_idx[idx] = rand() % n;
            A.val[idx] = (rand() % 100) / 10.0;
            idx++;
        }
    }
    A.row_ptr[n] = idx;
    return A;
}

int main() {
    vector<int> sizes = {10000, 50000, 100000};
    int nnz_per_row = 5;

    cout << left << setw(10) << "N" << setw(12) << "nnz"
         << setw(16) << "t_spmv_своя" << setw(16) << "t_spmv_eigen"
         << setw(12) << "Speedup" << setw(16) << "abs_err_y" << "\n";
    cout << string(84, '-') << "\n";

    for (int n : sizes) {
        CSR A = generate_random_csr(n, nnz_per_row);
        
        vector<Triplet<double>> triplets;
        triplets.reserve(A.nnz);
        for (int i = 0; i < n; ++i) {
            for (int j = A.row_ptr[i]; j < A.row_ptr[i+1]; ++j) {
                triplets.push_back(Triplet<double>(i, A.col_idx[j], A.val[j]));
            }
        }
        SparseMatrix<double> A_eigen(n, n);
        A_eigen.setFromTriplets(triplets.begin(), triplets.end());

        vector<double> x(n, 1.0), y_naive(n, 0.0), y_eigen(n, 0.0);

        Eigen::Map<Eigen::VectorXd> x_map(x.data(), n);
        Eigen::Map<Eigen::VectorXd> y_map(y_eigen.data(), n);

        spmv_csr(A, x, y_naive);
        y_map = A_eigen * x_map;

        vector<double> t_naive_runs;
        for (int r = 0; r < 100; ++r) {
            auto start = chrono::high_resolution_clock::now();
            spmv_csr(A, x, y_naive);
            auto end = chrono::high_resolution_clock::now();
            t_naive_runs.push_back(chrono::duration<double>(end - start).count());
        }

        vector<double> t_eigen_runs;
        for (int r = 0; r < 100; ++r) {
            auto start = chrono::high_resolution_clock::now();
            y_map = A_eigen * x_map;
            auto end = chrono::high_resolution_clock::now();
            t_eigen_runs.push_back(chrono::duration<double>(end - start).count());
        }

        double t_naive = get_median(t_naive_runs);
        double t_eigen = get_median(t_eigen_runs);

        double max_err = 0.0;
        for (int i = 0; i < n; ++i) {
            max_err = max(max_err, abs(y_naive[i] - y_eigen[i]));
        }

        cout << left << setw(10) << n << setw(12) << A.nnz
             << setw(16) << scientific << setprecision(3) << t_naive
             << setw(16) << scientific << setprecision(3) << t_eigen
             << setw(12) << fixed << setprecision(2) << (t_naive / t_eigen)
             << setw(16) << scientific << setprecision(3) << max_err << "\n";
    }
    return 0;
}