#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <chrono>
#include <cassert>
#include <string>
#include <omp.h>

using namespace std;

struct CSCMatrix {
    int N = 0;
    long long nnz = 0;
    vector<int>    col_ptr;
    vector<int>    row_idx;
    vector<double> values;
};

void spmv_parallel(const CSCMatrix& A, const vector<double>& x, 
                   vector<double>& y, vector<double>& y_local_buf) {
    int N = A.N;
    int nthreads = omp_get_max_threads();

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        double* my_y = &y_local_buf[(size_t)tid * N];

        for (int i = 0; i < N; ++i) my_y[i] = 0.0;

        #pragma omp for schedule(static)
        for (int j = 0; j < N; ++j) {
            double xj = x[j];
            if (xj == 0.0) continue;
            for (int t = A.col_ptr[j]; t < A.col_ptr[j + 1]; ++t) {
                my_y[A.row_idx[t]] += A.values[t] * xj;
            }
        }
    }

    #pragma omp parallel for schedule(static)
    for (int i = 0; i < N; ++i) {
        double s = 0.0;
        for (int t = 0; t < nthreads; ++t) {
            s += y_local_buf[(size_t)t * N + i];
        }
        y[i] = s;
    }
}

void spmv(const CSCMatrix& A, const vector<double>& x, vector<double>& y) {
    y.assign(A.N, 0.0);
    for (int j = 0; j < A.N; ++j) {
        double xj = x[j];
        if (xj == 0.0) continue;
        for (int t = A.col_ptr[j]; t < A.col_ptr[j + 1]; ++t) {
            y[A.row_idx[t]] += A.values[t] * xj;
        }
    }
}

CSCMatrix generateLaplacianCSC(int nx, int ny, double h) {
    assert(nx > 0 && ny > 0 && h > 0.0);
    int N = nx * ny;
    const double inv_h2 = 1.0 / (h * h);
    vector<int> coo_row, coo_col;
    vector<double> coo_val;
    coo_row.reserve((size_t)N * 5);
    coo_col.reserve((size_t)N * 5);
    coo_val.reserve((size_t)N * 5);
    auto add = [&](int r, int c, double v) {
        coo_row.push_back(r); coo_col.push_back(c); coo_val.push_back(v);
    };
    for (int i = 0; i < ny; ++i)
        for (int j = 0; j < nx; ++j) {
            int p = i * nx + j;
            add(p, p, 4.0 * inv_h2);
            if (j > 0)      add(p, p - 1, -inv_h2);
            if (j + 1 < nx) add(p, p + 1, -inv_h2);
            if (i > 0)      add(p, p - nx, -inv_h2);
            if (i + 1 < ny) add(p, p + nx, -inv_h2);
        }
    vector<int> col_count(N, 0);
    for (size_t k = 0; k < coo_col.size(); ++k) col_count[coo_col[k]]++;
    CSCMatrix A;
    A.N = N; A.nnz = (long long)coo_row.size();
    A.col_ptr.assign(N + 1, 0);
    for (int j = 0; j < N; ++j) A.col_ptr[j + 1] = A.col_ptr[j] + col_count[j];
    A.row_idx.assign(A.nnz, 0);
    A.values.assign(A.nnz, 0.0);
    vector<int> pos(A.col_ptr.begin(), A.col_ptr.end() - 1);
    for (size_t k = 0; k < coo_row.size(); ++k) {
        int c = coo_col[k]; int dst = pos[c]++;
        A.row_idx[dst] = coo_row[k]; A.values[dst] = coo_val[k];
    }
    for (int j = 0; j < N; ++j) {
        int b = A.col_ptr[j], e = A.col_ptr[j + 1];
        for (int a = b + 1; a < e; ++a) {
            int keyr = A.row_idx[a]; double keyv = A.values[a];
            int kk = a - 1;
            while (kk >= b && A.row_idx[kk] > keyr) {
                A.row_idx[kk + 1] = A.row_idx[kk];
                A.values[kk + 1] = A.values[kk]; --kk;
            }
            A.row_idx[kk + 1] = keyr; A.values[kk + 1] = keyv;
        }
    }
    return A;
}

vector<double> extractDiag(const CSCMatrix& A) {
    vector<double> d(A.N, 0.0);
    for (int j = 0; j < A.N; ++j)
        for (int t = A.col_ptr[j]; t < A.col_ptr[j + 1]; ++t)
            if (A.row_idx[t] == j) { d[j] = A.values[t]; break; }
    return d;
}

double dot(const vector<double>& a, const vector<double>& b) {
    double s = 0.0;
    #pragma omp parallel for reduction(+:s) schedule(static)
    for (int i = 0; i < (int)a.size(); ++i) s += a[i] * b[i];
    return s;
}

double norm2(const vector<double>& v) {
    double s = 0.0;
    #pragma omp parallel for reduction(+:s) schedule(static)
    for (int i = 0; i < (int)v.size(); ++i) s += v[i] * v[i];
    return sqrt(s);
}

double computeError(const vector<double>& x, const vector<double>& x_true) {
    double s = 0.0;
    #pragma omp parallel for reduction(+:s) schedule(static)
    for (int i = 0; i < (int)x.size(); ++i) {
        double d = x[i] - x_true[i];
        s += d * d;
    }
    return sqrt(s);
}

struct SolveResult {
    vector<double> x;
    int iter = 0;
    double residual = 0.0;
    double time_sec = 0.0;
    bool converged = false;
};

SolveResult jacobi(const CSCMatrix& A, const vector<double>& b,
                   const vector<double>& x0, double tol, int maxit, double omega) {
    auto t0 = chrono::high_resolution_clock::now();
    int N = A.N;
    int nthreads = omp_get_max_threads();
    vector<double> x = x0;
    vector<double> diag = extractDiag(A);
    double norm_b = norm2(b);
    vector<double> y(N), r(N);
    vector<double> y_local_buf((size_t)nthreads * N, 0.0);
    double res_norm = 0.0;
    int k = 0;
    bool converged = false;

    for (k = 0; k < maxit; ++k) {
        spmv_parallel(A, x, y, y_local_buf);
        
        #pragma omp parallel for schedule(static)
        for (int i = 0; i < N; ++i) r[i] = b[i] - y[i];
        res_norm = norm2(r);

        if (res_norm <= tol * max(1.0, norm_b)) { converged = true; ++k; break; }

        #pragma omp parallel for schedule(static)
        for (int i = 0; i < N; ++i) x[i] += omega * r[i] / diag[i];
    }

    auto t1 = chrono::high_resolution_clock::now();
    SolveResult res;
    res.x = x; res.iter = k; res.residual = res_norm;
    res.time_sec = chrono::duration<double>(t1 - t0).count();
    res.converged = converged;
    return res;
}

struct Problem {
    CSCMatrix A;
    vector<double> b, x_exact;
    int N = 0, nx = 0, ny = 0;
    double h = 0.0;
};

Problem buildProblem(int nx, int ny) {
    Problem P;
    P.nx = nx; P.ny = ny; P.h = 1.0 / (nx + 1); P.N = nx * ny;
    P.A = generateLaplacianCSC(nx, ny, P.h);
    P.x_exact.assign(P.N, 0.0);
    P.b.assign(P.N, 0.0);
    for (int i = 0; i < ny; ++i)
        for (int j = 0; j < nx; ++j) {
            double X = (j + 1) * P.h, Y = (i + 1) * P.h;
            P.x_exact[i * nx + j] = sin(M_PI * X) * sin(M_PI * Y);
        }
    spmv(P.A, P.x_exact, P.b);
    return P;
}

void testCSCAgainstManual() {
    cout << "\n--- Тест 1 ---\n";
    CSCMatrix A = generateLaplacianCSC(2, 2, 1.0);
    vector<int> ep = {0, 3, 6, 9, 12};
    vector<int> er = {0,1,2, 0,1,3, 0,2,3, 1,2,3};
    vector<double> ev = {4,-1,-1, -1,4,-1, -1,4,-1, -1,-1,4};
    bool ok = (A.N == 4) && (A.nnz == 12) && (A.col_ptr == ep) && (A.row_idx == er) && (A.values == ev);
    cout << "  Результат: " << (ok ? "GOOD" : "FAIL") << "\n";
    assert(ok);
}

void testSpmvManual() {
    cout << "\n--- Тест 2 ---\n";
    CSCMatrix A = generateLaplacianCSC(2, 2, 1.0);
    vector<double> x = {1.0, 2.0, 3.0, 4.0};
    vector<double> y;
    spmv(A, x, y);
    vector<double> expected = {
         4*1 - 1*2 - 1*3,
        -1*1 + 4*2 - 1*4,
        -1*1 + 4*3 - 1*4,
        -1*2 - 1*3 + 4*4
    };
    bool ok = (y.size() == expected.size());
    for (size_t i = 0; ok && i < y.size(); ++i)
        ok &= (fabs(y[i] - expected[i]) < 1e-12);
    cout << "  Результат: " << (ok ? "GOOD" : "FAIL") << "\n";
    assert(ok);
}

void runAllCscTests() {
    testCSCAgainstManual();
    testSpmvManual();
    cout << "\nВсе проверки CSC пройдены.\n";
}

void runExperimentGrids() {
    cout << "\n test: Влияние размера сетки (Якоби, omega=2/3)\n";
    vector<int> sizes = {8, 16, 32, 64, 128};
    double tol = 1e-6; int maxit = 200000; double omega = 2.0 / 3.0;
    cout << left << setw(10) << "Сетка" << setw(8) << "N" << setw(8) << "nnz"
         << setw(12) << "iter" << setw(14) << "time, s"
         << setw(16) << "residual" << setw(16) << "||x-x_exact||" << "\n";
    cout << string(84, '-') << "\n";
    for (int n : sizes) {
        Problem P = buildProblem(n, n);
        vector<double> x0(P.N, 0.0);
        SolveResult rj = jacobi(P.A, P.b, x0, tol, maxit, omega);
        double ej = computeError(rj.x, P.x_exact);
        cout << left << setw(10) << (to_string(n) + "x" + to_string(n))
             << setw(8) << P.N << setw(8) << P.A.nnz << setw(12) << rj.iter
             << setw(14) << fixed << setprecision(4) << rj.time_sec
             << setw(16) << scientific << setprecision(3) << rj.residual
             << setw(16) << scientific << setprecision(3) << ej << "\n";
    }
}

void runExperimentTol() {
    cout << "\n test: Влияние допуска tol (сетка 32x32, omega=2/3)\n";
    Problem P = buildProblem(32, 32);
    vector<double> x0(P.N, 0.0);
    double omega = 2.0 / 3.0; int maxit = 200000;
    vector<double> tols = {1e-2, 1e-4, 1e-6, 1e-8, 1e-10};
    cout << left << setw(12) << "tol" << setw(12) << "iter"
         << setw(16) << "residual" << setw(14) << "time, s"
         << setw(16) << "||x-x_exact||" << "\n";
    cout << string(70, '-') << "\n";
    for (double t : tols) {
        SolveResult r = jacobi(P.A, P.b, x0, t, maxit, omega);
        double e = computeError(r.x, P.x_exact);
        cout << left << setw(12) << scientific << setprecision(1) << t
             << setw(12) << r.iter << setw(16) << scientific << setprecision(3) << r.residual
             << setw(14) << fixed << setprecision(4) << r.time_sec
             << setw(16) << scientific << setprecision(3) << e << "\n";
    }
}

void runExperimentOmega() {
    cout << "\n test: Влияние omega (сетка 32x32)\n";
    Problem P = buildProblem(32, 32);
    vector<double> x0(P.N, 0.0);
    double tol = 1e-6; int maxit = 200000;
    vector<double> omegas = {0.5, 2.0/3.0, 0.8, 1.0, 1.1, 1.2, 1.3, 1.4};
    cout << left << setw(12) << "omega" << setw(10) << "iter"
         << setw(16) << "residual" << setw(14) << "time, s"
         << setw(10) << "conv" << setw(16) << "||x-x_exact||" << "\n";
    cout << string(78, '-') << "\n";
    for (double w : omegas) {
        SolveResult r = jacobi(P.A, P.b, x0, tol, maxit, w);
        double e = computeError(r.x, P.x_exact);
        cout << left << setw(12) << fixed << setprecision(3) << w
             << setw(10) << r.iter << setw(16) << scientific << setprecision(3) << r.residual
             << setw(14) << fixed << setprecision(4) << r.time_sec
             << setw(10) << (r.converged ? "yes" : "NO")
             << setw(16) << scientific << setprecision(3) << e << "\n";
    }
}

int main() {
    cout << "Число потоков OpenMP: " << omp_get_max_threads() << "\n";
    runAllCscTests();
    runExperimentGrids();
    runExperimentTol();
    runExperimentOmega();
    return 0;
}