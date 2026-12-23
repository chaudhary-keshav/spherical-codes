// Find better spherical codes: N points on a sphere in D dimensions, the closest two as far apart as possible.
//
//   search find D N start.txt out.txt seconds threads [seed]
//       start from a known code and look for a better arrangement
//   search refine D N in.txt out.txt record
//       let go slowly, until all touching pairs are equally close
//
// How it searches: ask for a little more distance than the known code has, so that all points press against each other.
// Change something (move one point into a gap, shake a group, squeeze everything), let all points relax, and keep the
// change if the pressure is lower. This is a known method: monotonic basin hopping with an overlap penalty.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>
using namespace std;
typedef vector<double> V;
static double now() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }

template <int D>
struct Solver {
  static const int M = 10;
  int N, S, L, its = 0;
  double so = 0;
  V g, p, xn, gn, s[M], y[M];
  double rho[M], al[M];
  Solver(int n) : N(n), S((n + 15) / 8 * 8), L(D * S), g(L), p(L), xn(L), gn(L) {
    for (int m = 0; m < M; m++) s[m].resize(L), y[m].resize(L);
  }
  // squared overlaps of all pairs that are closer than allowed; so = sum of the overlaps
  double eval(const double* __restrict x, double c, double* __restrict g) {
    double E = 0;
    so = 0;
    fill(g, g + L, 0.0);
    for (int i = 0; i < N - 1; i++) {
      double xi[D], gi[D] = {0};
      for (int d = 0; d < D; d++) xi[d] = x[d * S + i];
      for (int j = i + 1; j < N; j += 8) {
        double b[8] = {0};
        for (int d = 0; d < D; d++)
          for (int k = 0; k < 8; k++) b[k] += xi[d] * x[d * S + j + k];
        double mx = b[0];
        for (int k = 1; k < 8; k++) mx = max(mx, b[k]);
        if (mx > c)
          for (int k = 0; k < 8; k++)
            if (b[k] > c) {
              double o = b[k] - c, t = 2 * o;
              E += o * o;
              so += o;
              int q = j + k;
              for (int d = 0; d < D; d++) gi[d] += t * x[d * S + q], g[d * S + q] += t * xi[d];
            }
      }
      for (int d = 0; d < D; d++) g[d * S + i] += gi[d];
    }
    return E;
  }
  void tangent(const double* x, double* v) {
    for (int i = 0; i < N; i += 8) {
      double t[8] = {0};
      for (int d = 0; d < D; d++)
        for (int k = 0; k < 8; k++) t[k] += v[d * S + i + k] * x[d * S + i + k];
      for (int d = 0; d < D; d++)
        for (int k = 0; k < 8; k++) v[d * S + i + k] -= t[k] * x[d * S + i + k];
    }
  }
  void norm(double* x) {
    for (int i = 0; i < N; i++) {
      double t = 0;
      for (int d = 0; d < D; d++) t += x[d * S + i] * x[d * S + i];
      t = 1 / sqrt(t);
      for (int d = 0; d < D; d++) x[d * S + i] *= t;
    }
  }
  double dot(const V& a, const V& b) {
    double t = 0;
    for (int i = 0; i < L; i++) t += a[i] * b[i];
    return t;
  }
  double minimize(V& x, double c, int maxit, double tol) {
    double E = eval(x.data(), c, g.data());
    tangent(x.data(), g.data());
    int m = 0, top = 0;
    double old = E;
    double keep = so;
    for (int it = 1; it <= maxit && E > 1e-28; it++) {
      its++;
      for (int i = 0; i < L; i++) p[i] = -g[i];
      for (int q = 0; q < m; q++) {
        int k = (top - 1 - q + 2 * M) % M;
        al[k] = rho[k] * dot(s[k], p);
        for (int i = 0; i < L; i++) p[i] -= al[k] * y[k][i];
      }
      double h = m ? 1 / (rho[(top - 1 + M) % M] * dot(y[(top - 1 + M) % M], y[(top - 1 + M) % M])) : 0.25;
      for (int i = 0; i < L; i++) p[i] *= h;
      for (int q = m - 1; q >= 0; q--) {
        int k = (top - 1 - q + 2 * M) % M;
        double b = rho[k] * dot(y[k], p);
        for (int i = 0; i < L; i++) p[i] += (al[k] - b) * s[k][i];
      }
      double gp = dot(g, p);
      if (gp >= 0) {
        m = 0;
        for (int i = 0; i < L; i++) p[i] = -0.25 * g[i];
        gp = -0.25 * dot(g, g);
      }
      double mx = 0;
      for (int i = 0; i < N; i++) {
        double t = 0;
        for (int d = 0; d < D; d++) t += p[d * S + i] * p[d * S + i];
        mx = max(mx, t);
      }
      mx = sqrt(mx);
      double a = min(1.0, 0.15 / (mx + 1e-300)), En = 0;
      bool ok = false;
      for (int ls = 0; ls < 12; ls++, a *= 0.35) {
        for (int i = 0; i < L; i++) xn[i] = x[i] + a * p[i];
        norm(xn.data());
        En = eval(xn.data(), c, gn.data());
        if (En <= E + 1e-4 * a * gp) {
          ok = true;
          break;
        }
      }
      if (!ok) {
        if (m == 0) break;
        m = 0;
        continue;
      }
      tangent(xn.data(), gn.data());
      for (int i = 0; i < L; i++) s[top][i] = xn[i] - x[i], y[top][i] = gn[i] - g[i];
      double sy = dot(s[top], y[top]);
      if (sy > 1e-14 * sqrt(dot(s[top], s[top]) * dot(y[top], y[top]))) {
        rho[top] = 1 / sy;
        top = (top + 1) % M;
        m = min(m + 1, M);
      }
      x.swap(xn);
      g.swap(gn);
      E = En;
      keep = so;
      if (it % 10 == 0) {
        if (old - E < tol * E) break;
        old = E;
      }
    }
    so = keep;
    return E;
  }
  double largest(const V& x) {
    double r = -1;
    for (int i = 0; i < N; i++)
      for (int j = 0; j < i; j++) {
        double t = 0;
        for (int d = 0; d < D; d++) t += x[d * S + i] * x[d * S + j];
        r = max(r, t);
      }
    return r;
  }
  // weighted mean of the active cosines: the value this arrangement reaches once it is relaxed completely
  double value(V& x, double c, int maxit, double tol) {
    double E = minimize(x, c, maxit, tol);
    return E > 1e-28 ? c + E / so : largest(x);
  }
};

static double W[5] = {0.25, 0.45, 0.6, 0.65, 0.85};
template <int D>
int run(int N, const char* file, double secs, int T, double delta, int seed, const char* out) {
  Solver<D> z(N);
  int S = z.S;
  V x0(z.L, 0.0);
  FILE* f = fopen(file, "r");
  if (!f) return printf("no file %s\n", file), 1;
  for (int i = 0; i < N; i++)
    for (int d = 0; d < D; d++)
      if (fscanf(f, " %lf%*[,]", &x0[d * S + i]) != 1 && d < D - 1) return printf("bad file\n"), 1;
  fclose(f);
  z.norm(x0.data());
  double rec = z.largest(x0), c0 = rec - delta;
  const double fine = 1e-6;
  double e0 = z.minimize(x0, c0, 4000, fine), first = c0 + e0 / z.so, es = e0;
  mutex mu;
  double t0 = now(), tb = 0;
  long moves[6] = {0}, good[6] = {0}, second = 0;
  int version = 0;
  double bestv = first;
  auto work = [&](int id) {
    Solver<D> q(N);
    mt19937_64 rng(seed * 1000 + id);
    normal_distribution<double> G;
    uniform_real_distribution<double> U;
    V cur, x;
    double ec;
    int seen;
    {
      lock_guard<mutex> l(mu);
      cur = x0;
      ec = e0;
      seen = version;
    }
    long mv[6] = {0}, gd[6] = {0}, sec = 0;
    vector<pair<double, int>> near(N);
    double gap = sqrt(2 - 2 * rec);
    while (now() - t0 < secs) {
      if (seen != version) {
        lock_guard<mutex> l(mu);
        if (e0 < ec) cur = x0, ec = e0;
        seen = version;
      }
      x = cur;
      double u = U(rng);
      int type = u < W[0]   ? 0
                 : u < W[1] ? 1
                 : u < W[2] ? 2
                 : u < W[3] ? 3
                 : u < W[4] ? 4
                            : 5,
          how = type == 5   ? (U(rng) < 0.5 ? 1 : 0)
                : type == 4 ? 3
                            : type;
      mv[type]++;
      if (how == 0) {
        int i = U(rng) * N;
        double by[D], bv = 9;
        int tries = 20 + U(rng) * 400;  // one point goes into a gap somewhere else
        for (int t = 0; t < tries; t++) {
          double w[D], n = 0;
          for (int d = 0; d < D; d++) w[d] = G(rng), n += w[d] * w[d];
          n = 1 / sqrt(n);
          for (int d = 0; d < D; d++) w[d] *= n;
          double m = -1;
          for (int j = 0; j < N && m < bv; j++)
            if (j != i) {
              double t = 0;
              for (int d = 0; d < D; d++) t += w[d] * x[d * S + j];
              m = max(m, t);
            }
          if (m < bv) {
            bv = m;
            copy(w, w + D, by);
          }
        }
        for (int d = 0; d < D; d++) x[d * S + i] = by[d];
      } else if (how == 3) {
        double sg = gap * (0.02 + 0.1 * U(rng)) / sqrt((double)D);
        for (int i = 0; i < N; i++)
          for (int d = 0; d < D; d++) x[d * S + i] += sg * G(rng);
        q.norm(x.data());
      }  // shake everything a little
      else {
        double w[D];
        if (how == 1) {
          int i = U(rng) * N;
          for (int d = 0; d < D; d++) w[d] = x[d * S + i];
        } else
          for (int d = 0; d < D; d++) w[d] = G(rng);  // shake a small group
        int m = min(N, how == 1 ? 1 + (int)(U(rng) * 2 * D) : 2 + (int)(U(rng) * N / 4));
        for (int j = 0; j < N; j++) {
          double t = 0;
          for (int d = 0; d < D; d++) t += w[d] * x[d * S + j];
          near[j] = {-t, j};
        }
        partial_sort(near.begin(), near.begin() + m, near.end());
        double sg = gap * (how == 1 ? 0.1 + 0.7 * U(rng) : 0.05 + 0.3 * U(rng)) / sqrt((double)D);
        for (int k = 0; k < m; k++)
          for (int d = 0; d < D; d++) x[d * S + near[k].second] += sg * G(rng);
        q.norm(x.data());
      }
      if (type >= 4) {
        double big = delta * exp(log(3.0) + U(rng) * log(20.0));
        q.minimize(x, c0 - big, 200, 3e-3);
        if (big > 6 * delta) q.minimize(x, c0 - 0.3 * big, 150, 3e-3);
      }
      double e = q.minimize(x, c0, 250, 3e-3);
      if (e > ec * 1.04) continue;
      sec++;
      e = q.minimize(x, c0, 2500, fine);
      if (e < ec * (1 - 2e-5)) {
        gd[type]++;
        cur = x;
        ec = e;
        lock_guard<mutex> l(mu);
        if (e < e0) {
          e0 = e;
          x0 = x;
          version++;
          seen = version;
          tb = now() - t0;
          bestv = c0 + e / q.so;
        }
      }
    }
    lock_guard<mutex> l(mu);
    for (int k = 0; k < 6; k++) moves[k] += mv[k], good[k] += gd[k];
    second += sec;
  };
  vector<thread> th;
  for (int i = 0; i < T; i++) th.emplace_back(work, i);
  for (auto& t : th) t.join();
  if (e0 < es) {
    FILE* f = fopen(out, "w");
    for (int i = 0; i < N; i++)
      for (int d = 0; d < D; d++) fprintf(f, "%.17g%c", x0[d * S + i], d < D - 1 ? ',' : '\n');
    fclose(f);
  }
  printf(
      "%d %d list %.12f relaxed %.9f found about %.9f gain about %.1e at %.0fs, energy -%.2f%% | moves "
      "%ld/%ld/%ld/%ld/%ld/%ld better %ld/%ld/%ld/%ld/%ld/%ld closer %ld\n",
      D, N, rec, first, bestv, rec - bestv, tb, 100 * (1 - e0 / es), moves[0], moves[1], moves[2], moves[3], moves[4],
      moves[5], good[0], good[1], good[2], good[3], good[4], good[5], second);
  return 0;
}
// refine D N in out record : let go step by step until all touching pairs have the same cosine
template <int D>
int refine(int N, const char* file, const char* out, double rec) {
  Solver<D> z(N);
  int S = z.S;
  V x(z.L, 0.0);
  FILE* f = fopen(file, "r");
  if (!f) return 1;
  for (int i = 0; i < N; i++)
    for (int d = 0; d < D; d++)
      if (fscanf(f, " %lf%*[,]", &x[d * S + i]) != 1 && d < D - 1) return 1;
  fclose(f);
  z.norm(x.data());
  double t0 = now(), delta = 1e-4, best = z.largest(x), est = rec;
  V b = x;
  est = z.value(x, min(best, rec) - delta, 6000, 1e-8);
  for (delta /= 2; delta > 2e-10; delta /= 2.5) {
    est = z.value(x, est - delta, 12000, 1e-9);
    double m = z.largest(x);
    if (m < best) best = m, b = x;
    if (now() - t0 > 60) break;
  }
  f = fopen(out, "w");
  for (int i = 0; i < N; i++)
    for (int d = 0; d < D; d++) fprintf(f, "%.17g%c", b[d * S + i], d < D - 1 ? ',' : '\n');
  fclose(f);
  printf("%s %d,%d %s %.12f gain %+.2e (%.1fs)\n", best < rec - 1e-11 ? "BETTER" : "no    ", D, N, out, best,
         rec - best, now() - t0);
  return 0;
}
int main(int c, char** v) {
  if (c < 7) return printf("see the first lines of search.cpp\n"), 2;
  string how = v[1];
  int D = atoi(v[2]), N = atoi(v[3]);
#define X(d)                                                                                                       \
  if (D == d)                                                                                                      \
    return how == "find" ? run<d>(N, v[4], atof(v[6]), c > 7 ? atoi(v[7]) : 1, 1e-4, c > 8 ? atoi(v[8]) : 1, v[5]) \
                         : refine<d>(N, v[4], v[5], atof(v[6]));
  X(3)
  X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15) X(16) return printf("only 3 to 16 dimensions\n"), 2;
}
