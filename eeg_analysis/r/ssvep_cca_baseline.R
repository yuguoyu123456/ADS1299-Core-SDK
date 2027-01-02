# Educational SSVEP CCA baseline in R.
# EEG convention: samples x channels (supports 1..N channels safely).

ssvep_cca_baseline <- function(eeg, fs, frequencies, harmonics = 3) {
  X <- scale(as.matrix(eeg), center = TRUE, scale = TRUE)
  X[!is.finite(X)] <- 0
  n <- nrow(X)
  t <- (0:(n - 1)) / fs

  invsqrt <- function(C, ridge) {
    e <- eigen((C + t(C)) / 2, symmetric = TRUE)
    vals <- 1 / sqrt(pmax(e$values, ridge))
    e$vectors %*% diag(as.numeric(vals), nrow = length(vals), ncol = length(vals)) %*% t(e$vectors)
  }

  score_one <- function(f0) {
    valid_h <- (1:harmonics)[(1:harmonics) * f0 < (fs / 2)]
    if (length(valid_h) == 0) return(0)
    Y <- do.call(cbind, lapply(valid_h, function(h) {
      cbind(sin(2 * pi * h * f0 * t), cos(2 * pi * h * f0 * t))
    }))
    Y <- scale(Y, center = TRUE, scale = TRUE)
    Y[!is.finite(Y)] <- 0
    ridge <- 1e-8
    Cxx <- crossprod(X) / (n - 1) + diag(ridge, nrow = ncol(X), ncol = ncol(X))
    Cyy <- crossprod(Y) / (n - 1) + diag(ridge, nrow = ncol(Y), ncol = ncol(Y))
    Cxy <- crossprod(X, Y) / (n - 1)
    M <- invsqrt(Cxx, ridge) %*% Cxy %*% invsqrt(Cyy, ridge)
    min(max(svd(M, nu = 0, nv = 0)$d[1], 0), 1)
  }

  scores <- sapply(frequencies, score_one)
  list(best_frequency = frequencies[which.max(scores)], scores = scores)
}
