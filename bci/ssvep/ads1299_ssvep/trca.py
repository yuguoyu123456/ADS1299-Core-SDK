"""Calibration-based Task-Related Component Analysis (TRCA & Ensemble eTRCA) for SSVEP."""

from __future__ import annotations

from collections.abc import Sequence

import numpy as np
from scipy import linalg, signal

from .core import SSVEPDecision, as_eeg, decision_from_scores, validate_fs


def _validate_epochs(epochs: np.ndarray) -> np.ndarray:
    x = np.asarray(epochs, dtype=float)
    if x.ndim != 3:
        raise ValueError("epochs must be trials x samples x channels")
    if x.shape[0] < 2 or x.shape[1] < 8 or x.shape[2] < 1:
        raise ValueError("epochs require >=2 trials, >=8 samples and >=1 channel")
    if not np.all(np.isfinite(x)):
        raise ValueError("epochs contain NaN or Inf")
    return x


def trca_spatial_filter(epochs: np.ndarray, *, ridge: float = 1e-6) -> np.ndarray:
    """Estimate the leading TRCA spatial filter in O(N_trials) vectorized time."""
    trials = _validate_epochs(epochs)
    centered = signal.detrend(trials, axis=1, type="constant")
    _, _, n_channels = centered.shape

    # Vectorized identity: sum_{i != j} X_i^T X_j = (sum_i X_i)^T (sum_i X_i) - sum_i (X_i^T X_i)
    q = np.einsum("ntc,ntd->cd", centered, centered)
    sum_x = np.sum(centered, axis=0)
    s = sum_x.T @ sum_x - q

    ridge = float(ridge)
    if not np.isfinite(ridge) or ridge <= 0:
        raise ValueError("ridge must be positive and finite")
    scale = np.trace(q) / max(n_channels, 1)
    q_reg = q + max(scale * ridge, np.finfo(float).eps) * np.eye(n_channels)
    values, vectors = linalg.eigh(s, q_reg, check_finite=True)
    w = np.asarray(vectors[:, np.argmax(values)], dtype=float)
    norm = np.linalg.norm(w)
    if not np.isfinite(norm) or norm <= np.finfo(float).eps:
        raise ValueError("TRCA spatial filter is degenerate")
    return w / norm


def _corr_matrix(a: np.ndarray, b: np.ndarray) -> float:
    a_flat = np.asarray(a, dtype=float).ravel()
    b_flat = np.asarray(b, dtype=float).ravel()
    if len(a_flat) < 4:
        raise ValueError("too few samples for correlation")
    a_c = a_flat - np.mean(a_flat)
    b_c = b_flat - np.mean(b_flat)
    denom = np.linalg.norm(a_c) * np.linalg.norm(b_c)
    if denom <= np.finfo(float).eps:
        return 0.0
    return float(np.clip((a_c @ b_c) / denom, -1.0, 1.0))


class TRCAClassifier:
    """Supervised SSVEP classifier supporting standard TRCA and Ensemble TRCA (eTRCA)."""

    def __init__(
        self,
        fs: float,
        *,
        ridge: float = 1e-6,
        min_score: float | None = None,
        min_margin: float | None = None,
        absolute_correlation: bool = False,
        ensemble: bool = False,
    ) -> None:
        self.fs = validate_fs(fs)
        self.ridge = float(ridge)
        self.min_score = min_score
        self.min_margin = min_margin
        self.absolute_correlation = bool(absolute_correlation)
        self.ensemble = bool(ensemble)
        self.classes_: tuple[float, ...] | None = None
        self.filters_: dict[float, np.ndarray] = {}
        self.ensemble_matrix_: np.ndarray | None = None
        self.templates_: dict[float, np.ndarray] = {}

    def fit(self, epochs: np.ndarray, labels: Sequence[float]) -> "TRCAClassifier":
        x = np.asarray(epochs, dtype=float)
        if x.ndim != 3:
            raise ValueError("epochs must be trials x samples x channels")
        y = np.asarray(labels, dtype=float)
        if y.ndim != 1 or len(y) != x.shape[0]:
            raise ValueError("labels must contain one value per trial")
        if not np.all(np.isfinite(y)):
            raise ValueError("labels contain non-finite values")
        classes = tuple(float(v) for v in np.unique(y))
        if len(classes) < 2:
            raise ValueError("TRCA requires at least two classes")

        filters: dict[float, np.ndarray] = {}
        templates: dict[float, np.ndarray] = {}
        for cls in classes:
            trials = _validate_epochs(x[y == cls])
            w = trca_spatial_filter(trials, ridge=self.ridge)
            tpl = signal.detrend(np.mean(trials, axis=0), axis=0, type="constant")
            # Canonicalize spatial filter sign so average trial projection is positively aligned
            if np.mean([np.dot(signal.detrend(tr, axis=0, type="constant") @ w, tpl @ w) for tr in trials]) < 0:
                w = -w
            filters[cls] = w
            templates[cls] = tpl
        self.classes_ = classes
        self.filters_ = filters
        self.ensemble_matrix_ = np.column_stack([filters[c] for c in classes])
        self.templates_ = templates
        return self

    def _require_fit(self) -> None:
        if self.classes_ is None:
            raise RuntimeError("TRCAClassifier.fit must be called before prediction")

    def score_window(self, eeg: np.ndarray) -> dict[float, float]:
        self._require_fit()
        x = as_eeg(eeg)
        scores: dict[float, float] = {}
        assert self.classes_ is not None
        for cls in self.classes_:
            template = self.templates_[cls]
            n = min(len(x), len(template))
            if x.shape[1] != template.shape[1]:
                raise ValueError("EEG channel count differs from TRCA calibration data")
            x_det = signal.detrend(x[:n], axis=0, type="constant")
            t_det = signal.detrend(template[:n], axis=0, type="constant")
            proj_basis = self.ensemble_matrix_ if self.ensemble else self.filters_[cls]
            assert proj_basis is not None
            score = _corr_matrix(x_det @ proj_basis, t_det @ proj_basis)
            if self.absolute_correlation:
                score = abs(score)
            scores[cls] = float(score)
        return scores

    def predict(self, eeg: np.ndarray) -> SSVEPDecision:
        return decision_from_scores(
            self.score_window(eeg),
            min_score=self.min_score,
            min_margin=self.min_margin,
        )


class EnsembleTRCAClassifier(TRCAClassifier):
    """Convenience subclass enabling Nakanishi et al. (2018) Ensemble TRCA (eTRCA)."""

    def __init__(
        self,
        fs: float,
        *,
        ridge: float = 1e-6,
        min_score: float | None = None,
        min_margin: float | None = None,
        absolute_correlation: bool = False,
    ) -> None:
        super().__init__(
            fs,
            ridge=ridge,
            min_score=min_score,
            min_margin=min_margin,
            absolute_correlation=absolute_correlation,
            ensemble=True,
        )
