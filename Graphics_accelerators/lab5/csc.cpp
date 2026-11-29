#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <cassert>

using namespace std;

struct CSCMatrix {
    int N = 0;
    long long nnz = 0;
    vector<int>    col_ptr;
    vector<int>    row_idx;
    vector<double> values;
};

void spmv(const CSCMatrix& A, const vector<double>& x, vector<double>& y) {
    assert((int)x.size() == A.N);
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

double dot(const vector<double>& a, const vector<double>& b) {
    double s = 0.0;
    for (size_t i = 0; i < a.size(); ++i) s += a[i] * b[i];
    return s;
}

double norm2(const vector<double>& v) {
    return sqrt(dot(v, v));
}

void testCSCAgainstManual() {
    cout << "\n=== Тест 1: CSC для 2x2, h=1 (эталон из методички) ===\n";

    CSCMatrix A = generateLaplacianCSC(2, 2, 1.0);

    vector<int>    expected_col_ptr = {0, 3, 6, 9, 12};
    vector<int>    expected_row_idx = {0,1,2, 0,1,3, 0,2,3, 1,2,3};
    vector<double> expected_values  = {4,-1,-1, -1,4,-1, -1,4,-1, -1,-1,4};

    bool ok = true;
    ok &= (A.N == 4);
    ok &= (A.nnz == 12);
    ok &= (A.col_ptr == expected_col_ptr);
    ok &= (A.row_idx == expected_row_idx);
    ok &= (A.values  == expected_values);

    cout << "  col_ptr: ";
    for (int v : A.col_ptr) cout << v << " ";
    cout << "\n  row_idx: ";
    for (int v : A.row_idx) cout << v << " ";
    cout << "\n  values : ";
    for (double v : A.values) cout << v << " ";
    cout << "\n  Результат: " << (ok ? "OK (совпадает с методичкой)" : "FAIL") << "\n";
    assert(ok);
}

void testSymmetry(int nx, int ny, double h) {
    cout << "\n=== Тест 2: симметричность A = A^T ("
         << nx << "x" << ny << ", h=" << h << ") ===\n";

    CSCMatrix A = generateLaplacianCSC(nx, ny, h);
    int N = A.N;

    auto get = [&](int r, int c) -> double {
        int b = A.col_ptr[c], e = A.col_ptr[c + 1];
        for (int t = b; t < e; ++t)
            if (A.row_idx[t] == r) return A.values[t];
        return 0.0;
    };

    bool ok = true;
    for (int j = 0; j < N; ++j) {
        for (int t = A.col_ptr[j]; t < A.col_ptr[j + 1]; ++t) {
            int i = A.row_idx[t];
            double aij = A.values[t];
            double aji = get(j, i);
            if (fabs(aij - aji) > 1e-12) { ok = false; break; }
        }
        if (!ok) break;
    }
    cout << "  Результат: " << (ok ? "OK (A симметрична)" : "FAIL") << "\n";
    assert(ok);
}

void testPositiveDefinite(int nx, int ny, double h) {
    cout << "\n=== Тест 3: положительная определённость ("
         << nx << "x" << ny << ") ===\n";

    CSCMatrix A = generateLaplacianCSC(nx, ny, h);
    int N = A.N;

    vector<vector<double>> tests;
    tests.push_back(vector<double>(N, 1.0));
    for (int k = 0; k < 3; ++k) {
        vector<double> v(N);
        for (int i = 0; i < N; ++i)
            v[i] = sin(0.7 * i + 0.3 * k) + 0.1 * (i % 5);
        tests.push_back(v);
    }

    bool ok = true;
    for (auto& v : tests) {
        vector<double> Av;
        spmv(A, v, Av);
        double q = dot(v, Av);
        if (q <= 0.0) { ok = false; break; }
    }
    cout << "  Результат: " << (ok ? "OK (v^T A v > 0 для всех тестов)" : "FAIL") << "\n";
    assert(ok);
}

void testNnz(int nx, int ny) {
    cout << "\n=== Тест 4: число ненулевых (nnz) ===";

    CSCMatrix A = generateLaplacianCSC(nx, ny, 1.0 / (max(nx, ny) + 1));

    long long expected = (long long)nx * ny
                       + 2LL * (nx - 1) * ny
                       + 2LL * nx * (ny - 1);

    cout << "\n  Сетка " << nx << "x" << ny
         << ": nnz = " << A.nnz << ", ожидается " << expected << "\n";
    cout << "  Результат: " << (A.nnz == expected ? "OK" : "FAIL") << "\n";
    assert(A.nnz == expected);
}

void testSpmvManual() {
    cout << "\n=== Тест 5: spmv для 2x2, h=1 (сверка вручную) ===\n";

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

    cout << "  y = ";
    for (double v : y) cout << v << " ";
    cout << "\n  ожидалось: ";
    for (double v : expected) cout << v << " ";
    cout << "\n  Результат: " << (ok ? "OK" : "FAIL") << "\n";
    assert(ok);
}

int main() {
    cout << "=========== Вариант CSC — проверка пп.1-2 задания ===========\n";

    testCSCAgainstManual();
    testSpmvManual();

    testSymmetry(4, 4, 1.0 / 5);
    testSymmetry(8, 8, 1.0 / 9);
    testSymmetry(16, 8, 1.0 / 17);

    testPositiveDefinite(4, 4, 1.0 / 5);
    testPositiveDefinite(8, 8, 1.0 / 9);
    testPositiveDefinite(16, 8, 1.0 / 17);

    testNnz(4, 4);
    testNnz(8, 8);
    testNnz(16, 16);
    testNnz(16, 8);
    testNnz(32, 16);

    cout << "\nВсе проверки пройдены успешно.\n";
    return 0;
}