#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <chrono>

using namespace std;

struct CSCMatrix {
    int N = 0;
    long long nnz = 0;
    vector<int>    col_ptr;
    vector<int>    row_idx;
    vector<double> values;
};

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
    int N = nx * ny;
    const double inv_h2 = 1.0 / (h * h);

    vector<int>    coo_row;
    vector<int>    coo_col;
    vector<double> coo_val;
    coo_row.reserve((size_t)N * 5);
    coo_col.reserve((size_t)N * 5);
    coo_val.reserve((size_t)N * 5);

    auto add = [&](int r, int c, double v) {
        coo_row.push_back(r);
        coo_col.push_back(c);
        coo_val.push_back(v);
    };

    for (int i = 0; i < ny; ++i) {
        for (int j = 0; j < nx; ++j) {
            int p = i * nx + j;
            add(p, p, 4.0 * inv_h2);
            if (j > 0)      add(p, p - 1, -inv_h2);
            if (j + 1 < nx) add(p, p + 1, -inv_h2);
            if (i > 0)      add(p, p - nx, -inv_h2);
            if (i + 1 < ny) add(p, p + nx, -inv_h2);
        }
    }

    vector<int> col_count(N, 0);
    for (size_t k = 0; k < coo_col.size(); ++k) col_count[coo_col[k]]++;

    CSCMatrix A;
    A.N   = N;
    A.nnz = (long long)coo_row.size();

    A.col_ptr.assign(N + 1, 0);
    for (int j = 0; j < N; ++j) A.col_ptr[j + 1] = A.col_ptr[j] + col_count[j];

    A.row_idx.assign(A.nnz, 0);
    A.values.assign(A.nnz, 0.0);

    vector<int> pos(A.col_ptr.begin(), A.col_ptr.end() - 1);

    for (size_t k = 0; k < coo_row.size(); ++k) {
        int c = coo_col[k];
        int dst = pos[c]++;
        A.row_idx[dst] = coo_row[k];
        A.values[dst]  = coo_val[k];
    }

    for (int j = 0; j < N; ++j) {
        int b = A.col_ptr[j], e = A.col_ptr[j + 1];
        for (int a = b + 1; a < e; ++a) {
            int    keyr = A.row_idx[a];
            double keyv = A.values[a];
            int kk = a - 1;
            while (kk >= b && A.row_idx[kk] > keyr) {
                A.row_idx[kk + 1] = A.row_idx[kk];
                A.values[kk + 1]  = A.values[kk];
                --kk;
            }
            A.row_idx[kk + 1] = keyr;
            A.values[kk + 1]  = keyv;
        }
    }

    return A;
}

vector<double> extractDiag(const CSCMatrix& A) {
    vector<double> d(A.N, 0.0);
    for (int j = 0; j < A.N; ++j) {
        for (int t = A.col_ptr[j]; t < A.col_ptr[j + 1]; ++t) {
            if (A.row_idx[t] == j) { d[j] = A.values[t]; break; }
        }
    }
    return d;
}

double norm2(const vector<double>& v) {
    double s = 0.0;
    for (double x : v) s += x * x;
    return sqrt(s);
}

double dot(const vector<double>& a, const vector<double>& b) {
    double s = 0.0;
    for (size_t i = 0; i < a.size(); ++i) s += a[i] * b[i];
    return s;
}

struct SolveResult {
    vector<double> x;
    int iter = 0;
    double residual = 0.0;
    double time_sec = 0.0;
    bool converged = false;
    double error = 0.0;
};

SolveResult jacobi(const CSCMatrix& A, const vector<double>& b,
                   const vector<double>& x0, double tol, int maxit, double omega) {
    auto t0 = chrono::high_resolution_clock::now();

    int N = A.N;
    vector<double> x = x0;
    vector<double> diag = extractDiag(A);
    double norm_b = norm2(b);

    vector<double> y(N), r(N);
    double res_norm = 0.0;
    int k = 0;
    bool converged = false;

    for (k = 0; k < maxit; ++k) {
        spmv(A, x, y);
        for (int i = 0; i < N; ++i) r[i] = b[i] - y[i];
        res_norm = norm2(r);

        if (res_norm <= tol * max(1.0, norm_b)) {
            converged = true;
            ++k;
            break;
        }
        for (int i = 0; i < N; ++i) {
            x[i] += omega * r[i] / diag[i];
        }
    }

    auto t1 = chrono::high_resolution_clock::now();
    SolveResult res;
    res.x = x;
    res.iter = k;
    res.residual = res_norm;
    res.time_sec = chrono::duration<double>(t1 - t0).count();
    res.converged = converged;
    return res;
}

SolveResult conjugateGradient(const CSCMatrix& A, const vector<double>& b,
                              const vector<double>& x0, double tol, int maxit) {
    auto t0 = chrono::high_resolution_clock::now();

    int N = A.N;
    vector<double> x = x0;
    vector<double> r(N), p(N), Ap(N);
    double norm_b = norm2(b);

    spmv(A, x, Ap);
    for (int i = 0; i < N; ++i) r[i] = b[i] - Ap[i];
    p = r;
    double rs_old = dot(r, r);
    double res_norm = sqrt(rs_old);

    int k = 0;
    bool converged = false;

    for (k = 0; k < maxit; ++k) {
        if (res_norm <= tol * max(1.0, norm_b)) { converged = true; break; }

        spmv(A, p, Ap);
        double pAp = dot(p, Ap);
        if (fabs(pAp) < 1e-300) break;

        double alpha = rs_old / pAp;
        for (int i = 0; i < N; ++i) x[i] += alpha * p[i];
        for (int i = 0; i < N; ++i) r[i] -= alpha * Ap[i];

        double rs_new = dot(r, r);
        res_norm = sqrt(rs_new);

        double beta = rs_new / rs_old;
        for (int i = 0; i < N; ++i) p[i] = r[i] + beta * p[i];
        rs_old = rs_new;
    }

    auto t1 = chrono::high_resolution_clock::now();
    SolveResult res;
    res.x = x;
    res.iter = k;
    res.residual = res_norm;
    res.time_sec = chrono::duration<double>(t1 - t0).count();
    res.converged = converged;
    return res;
}

double computeError(const vector<double>& x, const vector<double>& x_true) {
    double s = 0.0;
    for (size_t i = 0; i < x.size(); ++i) {
        double d = x[i] - x_true[i];
        s += d * d;
    }
    return sqrt(s);
}

struct Problem {
    CSCMatrix A;
    vector<double> b;
    vector<double> x_true;
    int N = 0;
    int nx = 0, ny = 0;
    double h = 0.0;
};

Problem buildProblem(int nx, int ny) {
    Problem P;
    P.nx = nx;
    P.ny = ny;
    P.h = 1.0 / (nx + 1);
    P.N = nx * ny;
    P.A = generateLaplacianCSC(nx, ny, P.h);

    P.x_true.assign(P.N, 0.0);
    P.b.assign(P.N, 0.0);

    for (int i = 0; i < ny; ++i) {
        for (int j = 0; j < nx; ++j) {
            double X = (j + 1) * P.h;
            double Y = (i + 1) * P.h;
            P.x_true[i * nx + j] = sin(M_PI * X) * sin(M_PI * Y);
        }
    }

    spmv(P.A, P.x_true, P.b);
    return P;
}

void runExperimentGrids() {
    cout << "\n============================================================\n";
    cout << " ЭКСПЕРИМЕНТ 1. Влияние размера сетки\n";
    cout << "============================================================\n";

    vector<pair<int,int>> grids = {
        {8,8}, {16,16}, {32,32}, {64,64}, {128,128},
        {16,8}, {32,16}, {64,32}
    };

    double tol = 1e-6;
    int maxit = 200000;
    double omega = 2.0 / 3.0;

    cout << left
         << setw(10) << "Сетка"
         << setw(8)  << "N"
         << setw(8)  << "nnz"
         << setw(12) << "Jac iter"
         << setw(12) << "Jac time"
         << setw(12) << "CG iter"
         << setw(12) << "CG time"
         << setw(14) << "Jac err"
         << setw(14) << "CG err" << "\n";
    cout << string(102, '-') << "\n";

    for (auto& g : grids) {
        int nx = g.first, ny = g.second;
        Problem P = buildProblem(nx, ny);
        vector<double> x0(P.N, 0.0);

        SolveResult rj = jacobi(P.A, P.b, x0, tol, maxit, omega);
        SolveResult rc = conjugateGradient(P.A, P.b, x0, tol, maxit);

        rj.error = computeError(rj.x, P.x_true);
        rc.error = computeError(rc.x, P.x_true);

        cout << left
             << setw(10) << (to_string(nx) + "x" + to_string(ny))
             << setw(8)  << P.N
             << setw(8)  << P.A.nnz
             << setw(12) << rj.iter
             << setw(12) << fixed << setprecision(4) << rj.time_sec
             << setw(12) << rc.iter
             << setw(12) << fixed << setprecision(4) << rc.time_sec
             << setw(14) << scientific << setprecision(3) << rj.error
             << setw(14) << scientific << setprecision(3) << rc.error
             << "\n";
    }
}

void runExperimentTol() {
    cout << "\n============================================================\n";
    cout << " ЭКСПЕРИМЕНТ 2. Влияние допуска tol (сетка 32x32)\n";
    cout << "============================================================\n";

    int nx = 32, ny = 32;
    Problem P = buildProblem(nx, ny);
    vector<double> x0(P.N, 0.0);
    double omega = 2.0 / 3.0;
    int maxit = 200000;

    vector<double> tols = {1e-2, 1e-4, 1e-6, 1e-8, 1e-10};

    cout << left
         << setw(12) << "tol"
         << setw(12) << "Jac iter"
         << setw(14) << "Jac resid"
         << setw(12) << "CG iter"
         << setw(14) << "CG resid" << "\n";
    cout << string(64, '-') << "\n";

    for (double t : tols) {
        SolveResult rj = jacobi(P.A, P.b, x0, t, maxit, omega);
        SolveResult rc = conjugateGradient(P.A, P.b, x0, t, maxit);

        cout << left
             << setw(12) << scientific << setprecision(1) << t
             << setw(12) << rj.iter
             << setw(14) << scientific << setprecision(3) << rj.residual
             << setw(12) << rc.iter
             << setw(14) << scientific << setprecision(3) << rc.residual
             << "\n";
    }
}

void runExperimentOmega() {
    cout << "\n============================================================\n";
    cout << " ЭКСПЕРИМЕНТ 3. Влияние параметра omega (сетка 32x32)\n";
    cout << "============================================================\n";

    int nx = 32, ny = 32;
    Problem P = buildProblem(nx, ny);
    vector<double> x0(P.N, 0.0);
    double tol = 1e-6;
    int maxit = 200000;

    vector<double> omegas = {0.5, 2.0/3.0, 0.8, 1.0, 1.1, 1.2, 1.3, 1.4};

    cout << left
         << setw(12) << "omega"
         << setw(12) << "iter"
         << setw(14) << "residual"
         << setw(12) << "time, s"
         << setw(10) << "conv" << "\n";
    cout << string(60, '-') << "\n";

    for (double w : omegas) {
        SolveResult r = jacobi(P.A, P.b, x0, tol, maxit, w);

        cout << left
             << setw(12) << fixed << setprecision(3) << w
             << setw(12) << r.iter
             << setw(14) << scientific << setprecision(3) << r.residual
             << setw(12) << fixed << setprecision(4) << r.time_sec
             << setw(10) << (r.converged ? "yes" : "NO")
             << "\n";
    }
}

int main() {
    cout << "=========== Вариант 4 (CSC) — численные эксперименты ===========\n";

    runExperimentGrids();
    runExperimentTol();
    runExperimentOmega();

    cout << "\nГотово.\n";
    return 0;
}