"""Reusable EEG feature extraction helpers (time, Hjorth, spectral, nonlinear)."""

from __future__ import annotations

import math
import numpy as np
from scipy import stats

from .core import as_continuous
from .spectral import (
    BandPowerResult,
    alpha_peak_frequency,
    bandpower,
    individual_alpha_frequency,
    spectral_edge_frequency,
    spectral_entropy,
    welch_psd,
)


def time_domain_features(data: np.ndarray) -> dict[str, np.ndarray]:
    """Compute common channel-wise time-domain descriptors."""
    x, _ = as_continuous(data)
    finite = np.isfinite(x)
    if not np.all(finite):
        x = np.where(finite, x, np.nan)
    centered = x - np.nanmean(x, axis=0, keepdims=True)
    return {
        "mean": np.nanmean(x, axis=0),
        "std": np.nanstd(x, axis=0, ddof=1),
        "variance": np.nanvar(x, axis=0, ddof=1),
        "rms": np.sqrt(np.nanmean(x**2, axis=0)),
        "peak_to_peak": np.nanmax(x, axis=0) - np.nanmin(x, axis=0),
        "mean_absolute": np.nanmean(np.abs(x), axis=0),
        "mean_absolute_deviation": np.nanmean(np.abs(centered), axis=0),
        "skewness": stats.skew(x, axis=0, nan_policy="omit", bias=False),
        "kurtosis_excess": stats.kurtosis(x, axis=0, nan_policy="omit", fisher=True, bias=False),
    }


def hjorth_parameters(data: np.ndarray) -> dict[str, np.ndarray]:
    """Compute Hjorth activity, mobility and complexity per channel."""
    x, _ = as_continuous(data)
    if np.isnan(x).any():
        raise ValueError("hjorth_parameters does not accept NaN values")
    dx = np.diff(x, axis=0)
    ddx = np.diff(dx, axis=0)
    var0 = np.var(x, axis=0)
    var1 = np.var(dx, axis=0)
    var2 = np.var(ddx, axis=0)
    mobility = np.sqrt(np.divide(var1, var0, out=np.zeros_like(var0), where=var0 > 0))
    mobility_dx = np.sqrt(np.divide(var2, var1, out=np.zeros_like(var1), where=var1 > 0))
    complexity = np.divide(
        mobility_dx,
        mobility,
        out=np.zeros_like(mobility),
        where=mobility > 0,
    )
    return {"activity": var0, "mobility": mobility, "complexity": complexity}


def line_length(data: np.ndarray) -> np.ndarray:
    """Return average absolute first difference for each channel."""
    x, _ = as_continuous(data)
    return np.nanmean(np.abs(np.diff(x, axis=0)), axis=0)


def zero_crossing_rate(data: np.ndarray, threshold: float = 0.0) -> np.ndarray:
    """Fraction of adjacent samples that cross a threshold per channel."""
    x, _ = as_continuous(data)
    centered = x - float(threshold)
    valid = np.isfinite(centered[:-1]) & np.isfinite(centered[1:])
    crossings = ((centered[:-1] < 0) & (centered[1:] >= 0)) | (
        (centered[:-1] >= 0) & (centered[1:] < 0)
    )
    numerator = np.sum(crossings & valid, axis=0)
    denominator = np.sum(valid, axis=0)
    return np.divide(
        numerator,
        denominator,
        out=np.full(x.shape[1], np.nan, dtype=float),
        where=denominator > 0,
    )


def slope_sign_changes(data: np.ndarray, threshold: float = 0.0) -> np.ndarray:
    """Count normalized slope-sign changes, an educational complexity feature."""
    x, _ = as_continuous(data)
    dx = np.diff(x, axis=0)
    if dx.shape[0] < 2:
        return np.zeros(x.shape[1], dtype=float)
    left = dx[:-1]
    right = dx[1:]
    valid = np.isfinite(left) & np.isfinite(right)
    change = ((left > threshold) & (right < -threshold)) | (
        (left < -threshold) & (right > threshold)
    )
    denominator = np.sum(valid, axis=0)
    return np.divide(
        np.sum(change & valid, axis=0),
        denominator,
        out=np.full(x.shape[1], np.nan, dtype=float),
        where=denominator > 0,
    )


def permutation_entropy(
    data: np.ndarray,
    *,
    order: int = 3,
    delay: int = 1,
    normalize: bool = True,
) -> np.ndarray:
    """Compute ordinal Permutation Entropy (Bandt & Pompe, 2002) per channel."""
    if order < 2 or order > 7:
        raise ValueError("order must be in 2..7")
    if delay < 1:
        raise ValueError("delay must be >= 1")
    x, _ = as_continuous(data)
    if not np.all(np.isfinite(x)):
        raise ValueError("permutation_entropy does not accept NaN or Inf values")
    n_samples, n_channels = x.shape
    span = (order - 1) * delay
    if n_samples <= span + 1:
        raise ValueError("signal too short for requested permutation order/delay")

    n_motifs = n_samples - span
    multipliers = (order ** np.arange(order, dtype=np.int64))[None, :]
    max_h = math.log2(math.factorial(order))
    out = np.zeros(n_channels, dtype=float)

    for ch in range(n_channels):
        embedded = np.column_stack([x[k * delay : k * delay + n_motifs, ch] for k in range(order)])
        ranks = np.argsort(embedded, axis=1, kind="mergesort")
        codes = np.sum(ranks * multipliers, axis=1)
        _, counts = np.unique(codes, return_counts=True)
        probs = counts / float(n_motifs)
        h = float(-np.sum(probs * np.log2(probs)))
        out[ch] = (h / max_h) if (normalize and max_h > 0) else h
    return out


def sample_entropy(
    data: np.ndarray,
    *,
    m: int = 2,
    r_ratio: float = 0.2,
    max_samples: int = 600,
) -> np.ndarray:
    """Compute Richman-Moorman Sample Entropy per channel (decimated safely if > max_samples)."""
    if m < 1 or r_ratio <= 0:
        raise ValueError("m must be >= 1 and r_ratio > 0")
    x, _ = as_continuous(data)
    if not np.all(np.isfinite(x)):
        raise ValueError("sample_entropy does not accept NaN or Inf values")
    if x.shape[0] > max_samples:
        step = max(1, x.shape[0] // max_samples)
        x = x[::step]
    n_samples, n_channels = x.shape
    if n_samples < m + 4:
        raise ValueError("signal too short for sample_entropy")

    out = np.full(n_channels, np.nan, dtype=float)
    for ch in range(n_channels):
        s = x[:, ch]
        tol = r_ratio * float(np.std(s, ddof=1))
        if tol <= 0:
            out[ch] = 0.0
            continue
        n_m = n_samples - m
        t_m = np.column_stack([s[k : k + n_m] for k in range(m)])
        t_m1 = np.column_stack([s[k : k + n_m] for k in range(m + 1)])
        dist_m = np.max(np.abs(t_m[:, None, :] - t_m[None, :, :]), axis=2)
        dist_m1 = np.max(np.abs(t_m1[:, None, :] - t_m1[None, :, :]), axis=2)
        b_matches = int(np.sum(dist_m <= tol) - n_m)
        a_matches = int(np.sum(dist_m1 <= tol) - n_m)
        if b_matches > 0 and a_matches > 0:
            out[ch] = -math.log(a_matches / b_matches)
        elif b_matches > 0:
            out[ch] = math.log(b_matches)
        else:
            out[ch] = 0.0
    return out


def extract_feature_table(
    data: np.ndarray,
    fs: float,
    *,
    include_bandpower: bool = True,
    include_alpha_peak: bool = True,
    include_entropy: bool = True,
    precomputed_psd: tuple[np.ndarray, np.ndarray] | None = None,
    precomputed_bandpower: BandPowerResult | None = None,
) -> dict[str, np.ndarray]:
    """Build a flat feature dictionary suitable for ML/tabular export."""
    features = time_domain_features(data)
    hjorth = hjorth_parameters(data)
    features.update({f"hjorth_{name}": value for name, value in hjorth.items()})
    features["line_length"] = line_length(data)
    features["zero_crossing_rate"] = zero_crossing_rate(data)
    features["slope_sign_changes"] = slope_sign_changes(data)
    features["permutation_entropy"] = permutation_entropy(data)

    need_psd = include_bandpower or include_alpha_peak or include_entropy
    psd_pair = precomputed_psd
    if need_psd and psd_pair is None:
        if precomputed_bandpower is not None:
            psd_pair = (precomputed_bandpower.frequencies, precomputed_bandpower.psd)
        else:
            psd_pair = welch_psd(data, fs)

    if include_bandpower:
        bp = precomputed_bandpower or bandpower(data, fs, precomputed_psd=psd_pair)
        for name, value in bp.absolute.items():
            features[f"bandpower_{name}_absolute"] = value
        for name, value in bp.relative.items():
            features[f"bandpower_{name}_relative"] = value
    if include_alpha_peak:
        features["alpha_peak_hz"] = alpha_peak_frequency(data, fs, precomputed_psd=psd_pair)
        features["iaf_cog_hz"] = individual_alpha_frequency(data, fs, precomputed_psd=psd_pair)
    if include_entropy:
        features["spectral_entropy"] = spectral_entropy(data, fs, precomputed_psd=psd_pair)
        features["sef95_hz"] = spectral_edge_frequency(data, fs, precomputed_psd=psd_pair)
    return features
