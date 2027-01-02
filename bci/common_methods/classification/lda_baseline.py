"""Multi-class regularized Linear Discriminant Analysis (Shrinkage LDA).

Kept pure NumPy so BCI pipelines work without scikit-learn, and includes direct
C11 weight export (`export_c_linear_weights`) compatible with
`ads1299_linear_classify()` in `firmware/common/dsp/ads1299_dsp.h`.
"""

from __future__ import annotations

import numpy as np


class RegularizedLDA:
    def __init__(self, shrinkage: float = 0.1):
        if not 0.0 <= shrinkage <= 1.0:
            raise ValueError("shrinkage must be in [0, 1]")
        self.shrinkage = float(shrinkage)

    def fit(self, x: np.ndarray, y: np.ndarray) -> "RegularizedLDA":
        x = np.asarray(x, dtype=float)
        y = np.asarray(y)
        if x.ndim != 2 or len(x) != len(y):
            raise ValueError("x must be observations x features and align with y")
        if not np.all(np.isfinite(x)):
            raise ValueError("x contains NaN or Inf values")
        classes = np.unique(y)
        if len(classes) < 2:
            raise ValueError("RegularizedLDA requires at least two classes")

        self.classes_ = classes
        means = []
        cov_sum = np.zeros((x.shape[1], x.shape[1]), dtype=float)
        denom = 0
        priors = []
        for c in classes:
            xc = x[y == c]
            if len(xc) < 2:
                raise ValueError("Need at least two observations per class")
            mu = np.mean(xc, axis=0)
            means.append(mu)
            centered = xc - mu
            cov_sum += centered.T @ centered
            denom += len(xc) - 1
            priors.append(len(xc) / len(x))

        cov = cov_sum / max(denom, 1)
        scale = np.trace(cov) / max(cov.shape[0], 1)
        target = max(scale, 1e-12) * np.eye(cov.shape[0])
        cov = (1.0 - self.shrinkage) * cov + self.shrinkage * target
        self.inv_cov_ = np.linalg.pinv(cov)
        self.means_ = np.asarray(means, dtype=float)
        self.priors_ = np.asarray(priors, dtype=float)
        self.coef_ = self.means_ @ self.inv_cov_  # (K, F)
        self.intercept_ = -0.5 * np.sum(self.means_ * self.coef_, axis=1) + np.log(self.priors_)
        return self

    def decision_function(self, x: np.ndarray) -> np.ndarray:
        arr = np.asarray(x, dtype=float)
        single = arr.ndim == 1
        if single:
            arr = arr[None, :]
        if arr.ndim != 2 or arr.shape[1] != self.coef_.shape[1]:
            raise ValueError("feature dimension mismatch in decision_function")
        scores = arr @ self.coef_.T + self.intercept_[None, :]
        return scores[0] if single else scores

    def predict_proba(self, x: np.ndarray) -> np.ndarray:
        arr = np.asarray(x, dtype=float)
        single = arr.ndim == 1
        scores = self.decision_function(arr[None, :] if single else arr)
        shifted = scores - np.max(scores, axis=1, keepdims=True)
        exp_s = np.exp(shifted)
        probs = exp_s / np.sum(exp_s, axis=1, keepdims=True)
        return probs[0] if single else probs

    def predict(self, x: np.ndarray):
        arr = np.asarray(x, dtype=float)
        if arr.ndim == 1:
            return self.classes_[int(np.argmax(self.decision_function(arr)))]
        scores = self.decision_function(arr)
        return self.classes_[np.argmax(scores, axis=1)]

    def export_c_linear_weights(self) -> tuple[np.ndarray, np.ndarray]:
        """Return (flat_class_weights_float32, class_biases_float32) for C11 ads1299_linear_classify()."""
        return (
            np.asarray(self.coef_, dtype=np.float32).ravel(),
            np.asarray(self.intercept_, dtype=np.float32).ravel(),
        )
