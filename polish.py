"""The last digits: move a refined code to its exact local optimum. Needs numpy and scipy.

    python3 polish.py codes/6_200.txt out.txt

1. A linear program finds the best small step and tells which pairs of points carry the load.
2. Newton steps make the cosines of exactly these pairs equal, up to the precision of the computer's numbers.
It counts as exact when no other pair is closer than these, to 13 decimal places.
"""
import sys

import numpy as np
from scipy.optimize import linprog
from scipy.sparse import coo_matrix, identity
from scipy.sparse.linalg import splu


def cosines(X):
    G = X @ X.T
    np.fill_diagonal(G, -2)
    return G


def derivative(X, i, j):
    """How the cosines of the pairs (i, j), minus a common value, change when points move along the sphere."""
    n, dim = X.shape
    e, m = dim - 1, len(i)
    k = np.arange(m)
    B = np.linalg.svd(X[:, None, :])[2][:, 1:, :]  # the directions along the sphere at every point
    a, b = np.einsum("mkd,md->mk", B[i], X[j]), np.einsum("mkd,md->mk", B[j], X[i])
    row = np.concatenate([np.repeat(k, e), np.repeat(k, e), k])
    col = np.concatenate([(p[:, None] * e + np.arange(e)).ravel() for p in (i, j)] + [np.full(m, n * e)])
    return B, coo_matrix((np.concatenate([a.ravel(), b.ravel(), -np.ones(m)]), (row, col)), (m, n * e + 1)).tocsr()


def move(X, B, u):
    Y = X + np.einsum("nk,nkd->nd", u.reshape(len(X), -1), B)
    return Y / np.linalg.norm(Y, axis=1, keepdims=True)


def best_step(X, r):
    """The best step in which no coordinate moves more than r, and the pairs that carry the load."""
    G = cosines(X)
    top = G.max()
    i, j = np.where(np.triu(G, 1) > top - 3 * r * X.shape[1] ** 0.5)
    B, A = derivative(X, i, j)
    n = A.shape[1] - 1
    s = linprog(np.r_[np.zeros(n), 1], A_ub=A, b_ub=(top - G[i, j]) / r, bounds=[(-1, 1)] * n + [(-4, 0)], method="highs-ipm")
    load = -s.ineqlin.marginals > 1e-9
    return move(X, B, r * s.x[:-1]), i[load], j[load]


def equalise(X, i, j):
    value = np.einsum("md,md->m", X[i], X[j]).mean()
    for _ in range(12):
        error = np.einsum("md,md->m", X[i], X[j]) - value
        if np.abs(error).max() < 3e-16:
            break
        B, J = derivative(X, i, j)
        K = (J @ J.T).tocsc()
        step = J.T @ splu(K + 1e-15 * identity(K.shape[0], format="csc")).solve(-error)
        X, value = move(X, B, step[:-1]), value + step[-1]
    return X, value


def polish(X, rounds=6, r=1e-5):
    """The polished code, and whether it is an exact local optimum."""
    X = X / np.linalg.norm(X, axis=1, keepdims=True)
    start = cosines(X).max()
    for _ in range(rounds):
        Y, i, j = best_step(X, r)
        Z, value = equalise(Y, i, j)
        top = cosines(Z).max()
        if top <= value + 3e-14 and top <= start + 1e-15:
            return Z, True
        X, r = Y if cosines(Y).max() < cosines(X).max() else X, r / 4
    return X, False


if __name__ == "__main__":
    code, exact = polish(np.loadtxt(sys.argv[1], delimiter=","))
    np.savetxt(sys.argv[2], code, delimiter=",", fmt="%.17g")
    print(f"largest cosine {cosines(code).max():.15f}, exact local optimum: {'yes' if exact else 'no'}")
