#include <iostream>
#include <vector>
#include <cmath>
#include <random>
#include <chrono>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <omp.h>
#include <lapacke.h>

using namespace std;

void generate_system(vector<double>& A, vector<double>& b, int n) {
    mt19937 rng(42);
    uniform_real_distribution<double> dist(-10.0, 10.0);
    A.assign(n * n, 0.0);
    b.assign(n, 0.0);
    for (int i = 0; i < n; ++i) {
        double row_sum = 0.0;
        for (int j = 0; j < n; ++j) {
            if (i != j) {
                A[i * n + j] = dist(rng);
                row_sum += fabs(A[i * n + j]);
            }
        }
        A[i * n + i] = row_sum + 1.0;
        b[i] = dist(rng);
    }
}

vector<double> gauss_omp(const vector<double>& A_orig, const vector<double>& b_orig, int n) {
    vector<double> A = A_orig;
    vector<double> b = b_orig;
    vector<double> x(n, 0.0);

    for (int k = 0; k < n; ++k) {
        int pivot = k;
        double maxv = fabs(A[k * n + k]);
        for (int i = k + 1; i < n; ++i) {
            if (fabs(A[i * n + k]) > maxv) {
                maxv = fabs(A[i * n + k]);
                pivot = i;
            }
        }

        if (maxv < 1e-12) {
            cerr << "Матрица вырождена!\n";
            return x;
        }

        if (pivot != k) {
            #pragma omp parallel for schedule(static)
            for (int j = 0; j < n; ++j) {
                swap(A[k * n + j], A[pivot * n + j]);
            }
            swap(b[k], b[pivot]);
        }

        double pivot_val = A[k * n + k];

        #pragma omp parallel for schedule(static)
        for (int i = k + 1; i < n; ++i) {
            double factor = A[i * n + k] / pivot_val;
            A[i * n + k] = 0.0;
            for (int j = k + 1; j < n; ++j) {
                A[i * n + j] -= factor * A[k * n + j];
            }
            b[i] -= factor * b[k];
        }
    }

    for (int i = n - 1; i >= 0; --i) {
        double s = b[i];
        for (int j = i + 1; j < n; ++j) {
            s -= A[i * n + j] * x[j];
        }
        x[i] = s / A[i * n + i];
    }
    return x;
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

double compute_residual(const vector<double>& A, const vector<double>& x, const vector<double>& b, int n) {
    double max_res = 0.0;
    for (int i = 0; i < n; ++i) {
        double sum = 0.0;
        for (int j = 0; j < n; ++j) {
            sum += A[i * n + j] * x[j];
        }
        max_res = max(max_res, fabs(sum - b[i]));
    }
    return max_res;
}

int main(int argc, char** argv) {
    vector<int> sizes = {128, 256, 512, 1024};
    if (argc > 1) {
        sizes.clear();
        sizes.push_back(atoi(argv[1]));
    }

    cout << "Потоков OpenMP: " << omp_get_max_threads() << "\n";
    cout << left << setw(6) << "N" 
         << setw(14) << "t_naive" 
         << setw(14) << "t_lapack" 
         << setw(10) << "Speedup" 
         << setw(14) << "abs_err_x" 
         << setw(14) << "abs_err_res" << "\n";
    cout << string(72, '-') << "\n";

    for (int N : sizes) {
        vector<double> A_orig, b_orig;
        generate_system(A_orig, b_orig, N);

        vector<double> x_naive(N);
        vector<double> x_lapack(N);
        vector<lapack_int> ipiv(N);

        gauss_omp(A_orig, b_orig, N);
        {
            vector<double> A_copy = A_orig;
            vector<double> b_copy = b_orig;
            LAPACKE_dgesv(LAPACK_ROW_MAJOR, N, 1, A_copy.data(), N, ipiv.data(), b_copy.data(), 1);
        }

        vector<double> t_naive_runs;
        for (int r = 0; r < 5; ++r) {
            auto start = chrono::high_resolution_clock::now();
            x_naive = gauss_omp(A_orig, b_orig, N);
            auto end = chrono::high_resolution_clock::now();
            t_naive_runs.push_back(chrono::duration<double>(end - start).count());
        }

        vector<double> t_lapack_runs;
        for (int r = 0; r < 5; ++r) {
            vector<double> A_copy = A_orig;
            vector<double> b_copy = b_orig;
            auto start = chrono::high_resolution_clock::now();
            LAPACKE_dgesv(LAPACK_ROW_MAJOR, N, 1, A_copy.data(), N, ipiv.data(), b_copy.data(), 1);
            auto end = chrono::high_resolution_clock::now();
            t_lapack_runs.push_back(chrono::duration<double>(end - start).count());
            for (int i = 0; i < N; ++i) x_lapack[i] = b_copy[i];
        }

        double t_naive = get_median(t_naive_runs);
        double t_lapack = get_median(t_lapack_runs);
        double std_naive = get_stddev(t_naive_runs);

        double max_err_x = 0.0;
        for (int i = 0; i < N; ++i) {
            max_err_x = max(max_err_x, fabs(x_naive[i] - x_lapack[i]));
        }

        double max_res_naive = compute_residual(A_orig, x_naive, b_orig, N);

        cout << left << setw(6) << N 
             << setw(14) << fixed << setprecision(6) << t_naive
             << setw(14) << fixed << setprecision(6) << t_lapack
             << setw(10) << fixed << setprecision(2) << (t_naive / t_lapack)
             << setw(14) << scientific << setprecision(3) << max_err_x
             << setw(14) << scientific << setprecision(3) << max_res_naive << "\n";
        cout << "  stddev(naive) = " << std_naive << "\n";
    }

    return 0;
}