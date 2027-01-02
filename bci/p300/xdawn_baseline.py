"""xDAWN Spatial Filter & Spatio-Temporal ERP Feature Classifier for P300 BCI.

Implements Rivet et al. (2009) unsupervised/supervised target ERP SNR
maximization:
    argmax_w  (w^T Sigma_target w) / (w^T Sigma_total w)
Input epoch shape follows ADS1299-Core-SDK convention:
    ``epochs x samples x channels`` (``N x T x C``).
"""

from __future__ import annotations

from typing import Sequence

import numpy as np
from scipy.linalg import eigh


def fit_xdawn(
    epochs: np.ndarray,
    labels: Sequence[int],
    *,
    target_label: int = 1,
    n_components: int = 2,
    reg: float = 1e-3,
) -> np.ndarray:
    """Fit xDAWN spatial filters shaped ``(n_components, C)`` maximizing target ERP SNR."""
    x = np.asarray(epochs, dtype=float)
    y = np.asarray(labels)
    if x.ndim != 3 or len(y) != x.shape[0]:
        raise ValueError("epochs must be (n_epochs, n_samples, n_channels) aligned with labels")
    if not np.all(np.isfinite(x)):
        raise ValueError("epochs contain NaN or Inf values")

    target_mask = y == target_label
    if np.count_nonzero(target_mask) < 2:
        raise ValueError("fit_xdawn requires at least 2 target epochs")

    n_epochs, n_samples, n_channels = x.shape
    centered = x - np.mean(x, axis=1, keepdims=True)
    erp_target = np.mean(centered[target_mask], axis=0)  # (T, C)

    sigma_signal = (erp_target.T @ erp_target) / float(n_samples)
    flat_all = centered.reshape(n_epochs * n_samples, n_channels)
    sigma_total = (flat_all.T @ flat_all) / float(flat_all.shape[0])

    scale = float(np.trace(sigma_total)) / max(n_channels, 1)
    sigma_reg = (1.0 - reg) * sigma_total + max(reg, 1e-9) * max(scale, 1e-12) * np.eye(n_channels)

    vals, vecs = eigh(sigma_signal, sigma_reg)
    order = np.argsort(vals)[::-1]
    k = max(1, min(int(n_components), n_channels))
    w = vecs[:, order[:k]].T
    norms = np.linalg.norm(w, axis=1, keepdims=True)
    return w / np.maximum(norms, 1e-12)


def transform_xdawn_features(
    epochs: np.ndarray,
    filters: np.ndarray,
    *,
    decimate: int = 5,
) -> np.ndarray:
    """Project ``(N, T, C)`` epochs onto xDAWN components and vectorize decimated ERP waveforms."""
    x = np.asarray(epochs, dtype=float)
    w = np.asarray(filters, dtype=float)
    if x.ndim != 3 or w.ndim != 2 or x.shape[2] != w.shape[1]:
        raise ValueError("Expected epochs (N, T, C) and filters (K, C)")
    step = max(1, int(decimate))
    centered = x - np.mean(x, axis=1, keepdims=True)
    # (N, T, C) @ (C, K) -> (N, T, K)
    projected = np.einsum("ntc,kc->ntk", centered, w)
    # Average non-overlapping bins of width `step` to smooth high-frequency noise
    n_bins = projected.shape[1] // step
    if n_bins < 1:
        pooled = projected
    else:
        trimmed = projected[:, : n_bins * step, :].reshape(x.shape[0], n_bins, step, w.shape[0])
        pooled = np.mean(trimmed, axis=2)
    return pooled.reshape(x.shape[0], -1)
