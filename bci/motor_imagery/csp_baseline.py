"""Common Spatial Pattern (CSP) and Filter-Bank CSP (FBCSP) for Motor Imagery BCI.

Supports BOTH epoch layouts seamlessly:
  - ``trials x channels x samples`` (historical ``NCT`` layout)
  - ``trials x samples x channels`` (SDK-wide ``NTC`` layout from ``ads1299_eeg.epoch_data``)

Includes per-epoch temporal demeaning and trace-scaled diagonal regularization
so Common-Average-Referenced (CAR) rank-(C-1) data never triggers a singular
generalized eigenvalue crash.
"""

from __future__ import annotations

from typing import Sequence

import numpy as np
from scipy import signal
from scipy.linalg import eigh

DEFAULT_FBCSP_BANDS: tuple[tuple[float, float], ...] = (
    (4.0, 8.0),
    (8.0, 12.0),
    (12.0, 16.0),
    (16.0, 20.0),
    (20.0, 24.0),
    (24.0, 30.0),
)


def _to_nct(epochs: np.ndarray, *, axis_order: str = "auto", expected_channels: int | None = None) -> np.ndarray:
    x = np.asarray(epochs, dtype=float)
    if x.ndim != 3:
        raise ValueError("Expected 3-D epoch tensor")
    if not np.all(np.isfinite(x)):
        raise ValueError("Epochs contain NaN or Inf values")
    order = axis_order.upper()
    if order == "NCT":
        return x
    if order == "NTC":
        return np.swapaxes(x, 1, 2)
    if order != "AUTO":
        raise ValueError(f"Unknown axis_order {axis_order!r}; expected 'auto', 'NCT', or 'NTC'")
    if expected_channels is not None:
        if x.shape[1] == expected_channels and x.shape[2] != expected_channels:
            return x
        if x.shape[2] == expected_channels and x.shape[1] != expected_channels:
            return np.swapaxes(x, 1, 2)
    # In EEG epochs, time samples T (e.g. 125..2000) exceed channel count C (1..64)
    if x.shape[1] > x.shape[2]:
        return np.swapaxes(x, 1, 2)
    return x


def _cov_trace_norm(epoch_ct: np.ndarray) -> np.ndarray:
    centered = epoch_ct - np.mean(epoch_ct, axis=1, keepdims=True)
    c = centered @ centered.T
    tr = float(np.trace(c))
    if tr <= 0.0:
        raise ValueError("Degenerate zero-variance epoch covariance")
    return c / tr


def fit_csp(
    class_a: np.ndarray,
    class_b: np.ndarray,
    n_pairs: int = 2,
    *,
    reg: float = 1e-3,
    axis_order: str = "auto",
) -> np.ndarray:
    """Fit regularized two-class CSP spatial filters shaped ``(2*n_pairs, C)``."""
    a = _to_nct(class_a, axis_order=axis_order)
    b = _to_nct(class_b, axis_order=axis_order, expected_channels=a.shape[1])
    if a.shape[1] != b.shape[1]:
        raise ValueError("Channel count mismatch between class_a and class_b")
    n_channels = a.shape[1]
    if n_channels < 2:
        return np.ones((1, 1), dtype=float)
    if not 0.0 <= reg < 1.0:
        raise ValueError("reg must be in [0, 1)")

    ca = np.mean([_cov_trace_norm(e) for e in a], axis=0)
    cb = np.mean([_cov_trace_norm(e) for e in b], axis=0)
    composite = ca + cb
    scale = float(np.trace(composite)) / float(n_channels)
    ridge = max(reg, 1e-9) * max(scale, 1e-12)
    composite_reg = (1.0 - reg) * composite + ridge * np.eye(n_channels)

    vals, vecs = eigh(ca, composite_reg)
    order = np.argsort(vals)[::-1]
    vecs = vecs[:, order]
    k = max(1, min(int(n_pairs), n_channels // 2))
    return np.concatenate([vecs[:, :k], vecs[:, -k:]], axis=1).T


def transform_csp(
    epochs: np.ndarray,
    filters: np.ndarray,
    *,
    axis_order: str = "auto",
) -> np.ndarray:
    """Project epochs through CSP filters and extract normalized log-variance features."""
    filters = np.asarray(filters, dtype=float)
    x = _to_nct(epochs, axis_order=axis_order, expected_channels=filters.shape[1])
    if x.shape[1] != filters.shape[1]:
        raise ValueError("Epoch channel count does not match CSP filter dimension")
    centered = x - np.mean(x, axis=2, keepdims=True)
    # Vectorized spatial projection: (N, F, C) @ (N, C, T) -> (N, F, T)
    z = np.einsum("fc,nct->nft", filters, centered)
    var = np.var(z, axis=2)
    var = var / np.maximum(np.sum(var, axis=1, keepdims=True), 1e-15)
    return np.log(np.maximum(var, 1e-15))


class FilterBankCSP:
    """Multi-band Filter-Bank CSP (Ang et al., 2008) with Fisher-score feature selection."""

    def __init__(
        self,
        fs: float,
        *,
        bands: Sequence[tuple[float, float]] = DEFAULT_FBCSP_BANDS,
        n_pairs: int = 2,
        n_selected: int = 8,
        reg: float = 1e-3,
        filter_order: int = 4,
    ) -> None:
        if fs <= 0:
            raise ValueError("fs must be positive")
        self.fs = float(fs)
        self.bands = tuple((float(lo), float(hi)) for lo, hi in bands if hi < 0.5 * fs)
        if not self.bands:
            raise ValueError("No valid FBCSP sub-bands below Nyquist")
        self.n_pairs = int(n_pairs)
        self.n_selected = int(n_selected)
        self.reg = float(reg)
        self.filter_order = int(filter_order)
        self.sos_bank_: list[np.ndarray] = []
        self.csp_bank_: list[np.ndarray] = []
        self.selected_indices_: np.ndarray | None = None
        self.classes_: np.ndarray | None = None

    def _bandpass_nct(self, x_nct: np.ndarray, sos: np.ndarray) -> np.ndarray:
        return signal.sosfiltfilt(sos, x_nct, axis=2)

    def fit(self, epochs: np.ndarray, labels: Sequence[int], *, axis_order: str = "auto") -> "FilterBankCSP":
        x = _to_nct(epochs, axis_order=axis_order)
        y = np.asarray(labels)
        classes = np.unique(y)
        if len(classes) != 2 or len(y) != x.shape[0]:
            raise ValueError("FilterBankCSP requires binary labels aligned with epochs")
        self.classes_ = classes
        mask_a = y == classes[0]
        mask_b = y == classes[1]

        self.sos_bank_ = []
        self.csp_bank_ = []
        band_feats = []
        for lo, hi in self.bands:
            sos = signal.butter(self.filter_order, [lo, hi], btype="bandpass", fs=self.fs, output="sos")
            xb = self._bandpass_nct(x, sos)
            w = fit_csp(xb[mask_a], xb[mask_b], n_pairs=self.n_pairs, reg=self.reg, axis_order="NCT")
            fb = transform_csp(xb, w, axis_order="NCT")
            self.sos_bank_.append(sos)
            self.csp_bank_.append(w)
            band_feats.append(fb)

        all_feats = np.hstack(band_feats)
        fa = all_feats[mask_a]
        fb_cls = all_feats[mask_b]
        fisher = (np.mean(fa, axis=0) - np.mean(fb_cls, axis=0)) ** 2 / np.maximum(
            np.var(fa, axis=0) + np.var(fb_cls, axis=0), 1e-12
        )
        k = min(self.n_selected, all_feats.shape[1])
        self.selected_indices_ = np.argsort(fisher)[::-1][:k]
        return self

    def transform(self, epochs: np.ndarray, *, axis_order: str = "auto") -> np.ndarray:
        if self.selected_indices_ is None or not self.csp_bank_:
            raise RuntimeError("FilterBankCSP.fit must be called before transform")
        n_ch = self.csp_bank_[0].shape[1]
        x = _to_nct(epochs, axis_order=axis_order, expected_channels=n_ch)
        band_feats = [
            transform_csp(self._bandpass_nct(x, sos), w, axis_order="NCT")
            for sos, w in zip(self.sos_bank_, self.csp_bank_)
        ]
        return np.hstack(band_feats)[:, self.selected_indices_]


if __name__ == "__main__":
    rng = np.random.default_rng(1)
    a = rng.standard_normal((20, 8, 500))
    b = rng.standard_normal((20, 8, 500))
    a[:, 0, :] *= 2.0
    b[:, 7, :] *= 2.0
    w = fit_csp(a, b, n_pairs=2)
    print("CSP filters:", w.shape)
    print("Features:", transform_csp(a[:3], w).shape)
