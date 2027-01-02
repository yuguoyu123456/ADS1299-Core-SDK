"""Functional-connectivity measures for multi-channel ADS1299 EEG."""

from __future__ import annotations

import numpy as np
from scipy import signal

from .core import as_continuous, validate_frequency_range, validate_sampling_rate


def correlation_matrix(data: np.ndarray) -> np.ndarray:
    """Return channel-by-channel Pearson correlation matrix shaped (C, C)."""
    x, _ = as_continuous(data)
    if not np.all(np.isfinite(x)):
        raise ValueError("correlation_matrix does not accept NaN or Inf values")
    channels = x.shape[1]
    if channels == 1:
        return np.ones((1, 1), dtype=float)
    centered = x - np.mean(x, axis=0, keepdims=True)
    norms = np.linalg.norm(centered, axis=0)
    denom = np.outer(norms, norms)
    corr = np.divide(centered.T @ centered, denom, out=np.zeros((channels, channels)), where=denom > 0)
    np.fill_diagonal(corr, 1.0)
    return np.clip(corr, -1.0, 1.0)


def _cross_spectral_band_tensor(
    data: np.ndarray,
    fs: float,
    band: tuple[float, float],
    nperseg: int | None,
) -> np.ndarray:
    """Vectorized STFT cross-spectral matrix stack shaped (F_band, C, C)."""
    fs = validate_sampling_rate(fs)
    low, high = validate_frequency_range(band[0], band[1], fs)
    x, _ = as_continuous(data)
    if not np.all(np.isfinite(x)):
        raise ValueError("connectivity estimators do not accept NaN or Inf values")
    if nperseg is None:
        nperseg = min(x.shape[0], max(64, int(round(2.0 * fs))))
    nperseg = min(max(8, int(nperseg)), x.shape[0])
    freqs, _, zxx = signal.stft(
        x,
        fs=fs,
        axis=0,
        window="hann",
        nperseg=nperseg,
        noverlap=nperseg // 2,
        detrend="constant",
        boundary=None,
        padded=False,
    )
    # zxx shape from scipy.signal.stft with axis=0: (n_freqs, n_channels, n_frames)
    mask = (freqs >= low) & (freqs <= high)
    if not np.any(mask):
        return np.empty((0, x.shape[1], x.shape[1]), dtype=np.complex128)
    z_band = zxx[mask]  # (F, C, K)
    return np.einsum("fck,fdk->fcd", z_band, np.conj(z_band)) / max(z_band.shape[2], 1)


def coherence_matrix(
    data: np.ndarray,
    fs: float,
    *,
    band: tuple[float, float] = (8.0, 13.0),
    nperseg: int | None = None,
) -> np.ndarray:
    """Vectorized band-averaged magnitude-squared coherence matrix (C x C)."""
    csd = _cross_spectral_band_tensor(data, fs, band, nperseg)
    c = np.asarray(data).shape[1] if np.asarray(data).ndim == 2 else 1
    if csd.shape[0] == 0:
        out = np.full((c, c), np.nan, dtype=float)
        np.fill_diagonal(out, 1.0)
        return out
    pxx = np.real(np.diagonal(csd, axis1=1, axis2=2))  # (F, C)
    denom = pxx[:, :, None] * pxx[:, None, :]
    coh_f = np.divide(np.abs(csd) ** 2, denom, out=np.zeros_like(denom), where=denom > 0)
    result = np.mean(coh_f, axis=0)
    np.fill_diagonal(result, 1.0)
    return np.clip(result, 0.0, 1.0)


def imaginary_coherence(
    data: np.ndarray,
    fs: float,
    *,
    band: tuple[float, float] = (8.0, 13.0),
    nperseg: int | None = None,
) -> np.ndarray:
    """Volume-conduction-resistant absolute imaginary coherence (Nolte et al., 2004)."""
    csd = _cross_spectral_band_tensor(data, fs, band, nperseg)
    c = np.asarray(data).shape[1] if np.asarray(data).ndim == 2 else 1
    if csd.shape[0] == 0:
        return np.full((c, c), np.nan, dtype=float)
    pxx = np.real(np.diagonal(csd, axis1=1, axis2=2))
    denom = np.sqrt(np.maximum(pxx[:, :, None] * pxx[:, None, :], 0.0))
    icoh_f = np.divide(np.abs(np.imag(csd)), denom, out=np.zeros_like(denom), where=denom > 0)
    result = np.mean(icoh_f, axis=0)
    np.fill_diagonal(result, 0.0)
    return np.clip(result, 0.0, 1.0)


def weighted_phase_lag_index(
    data: np.ndarray,
    fs: float,
    *,
    band: tuple[float, float] = (8.0, 13.0),
    nperseg: int | None = None,
) -> np.ndarray:
    """Volume-conduction-resistant Weighted Phase Lag Index (wPLI; Vinck et al., 2011)."""
    fs = validate_sampling_rate(fs)
    low, high = validate_frequency_range(band[0], band[1], fs)
    x, _ = as_continuous(data)
    if not np.all(np.isfinite(x)):
        raise ValueError("weighted_phase_lag_index does not accept NaN or Inf values")
    if nperseg is None:
        nperseg = min(x.shape[0], max(64, int(round(2.0 * fs))))
    nperseg = min(max(8, int(nperseg)), x.shape[0])
    freqs, _, zxx = signal.stft(
        x, fs=fs, axis=0, window="hann", nperseg=nperseg,
        noverlap=nperseg // 2, detrend="constant", boundary=None, padded=False,
    )
    mask = (freqs >= low) & (freqs <= high)
    c = x.shape[1]
    if not np.any(mask):
        return np.full((c, c), np.nan, dtype=float)
    z_band = zxx[mask]  # (F, C, K)
    # Cross-spectrum per frame & frequency: imag(Z_c * conj(Z_d))
    im_csd = np.imag(z_band[:, :, None, :] * np.conj(z_band[:, None, :, :]))  # (F, C, C, K)
    num = np.abs(np.mean(im_csd, axis=(0, 3)))
    den = np.mean(np.abs(im_csd), axis=(0, 3))
    wpli = np.divide(num, den, out=np.zeros((c, c), dtype=float), where=den > 0)
    np.fill_diagonal(wpli, 0.0)
    return np.clip(wpli, 0.0, 1.0)


def phase_locking_value(
    data: np.ndarray,
    fs: float,
    *,
    band: tuple[float, float] = (8.0, 13.0),
    filter_order: int = 4,
) -> np.ndarray:
    """Vectorized channel-by-channel Phase-Locking Value (PLV) via Hilbert analytic phase."""
    fs = validate_sampling_rate(fs)
    low, high = validate_frequency_range(band[0], band[1], fs)
    x, _ = as_continuous(data)
    if not np.all(np.isfinite(x)):
        raise ValueError("phase_locking_value does not accept NaN or Inf values")
    sos = signal.butter(filter_order, [low, high], btype="bandpass", fs=fs, output="sos")
    filtered = signal.sosfiltfilt(sos, x, axis=0)
    phase = np.angle(signal.hilbert(filtered, axis=0))
    phasors = np.exp(1j * phase)
    result = np.abs(phasors.conj().T @ phasors) / float(phasors.shape[0])
    np.fill_diagonal(result, 1.0)
    return np.clip(result, 0.0, 1.0)
