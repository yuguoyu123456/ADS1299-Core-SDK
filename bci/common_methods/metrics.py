"""Shared evaluation metrics for multi-paradigm BCI (Wolpaw ITR, balanced accuracy, kappa)."""

from __future__ import annotations

import math
import numpy as np


def itr_bits_per_trial(n_classes: int, accuracy: float) -> float:
    """Wolpaw et al. (2002) Information Transfer Rate in bits per selection."""
    if n_classes < 2:
        raise ValueError("n_classes must be >= 2")
    if not 0.0 <= accuracy <= 1.0:
        raise ValueError("accuracy must be in [0, 1]")
    p = float(accuracy)
    n = float(n_classes)
    if p <= 1.0 / n:
        return 0.0
    if p >= 1.0 - 1e-12:
        return math.log2(n)
    q = (1.0 - p) / (n - 1.0)
    return math.log2(n) + p * math.log2(p) + (1.0 - p) * math.log2(q)


def itr_bits_per_minute(n_classes: int, accuracy: float, selection_time_seconds: float) -> float:
    """Wolpaw Information Transfer Rate in bits/minute given trial + gaze-shift duration."""
    if selection_time_seconds <= 0.0:
        raise ValueError("selection_time_seconds must be positive")
    return itr_bits_per_trial(n_classes, accuracy) * (60.0 / float(selection_time_seconds))


def balanced_accuracy_score(y_true: np.ndarray, y_pred: np.ndarray) -> float:
    yt = np.asarray(y_true)
    yp = np.asarray(y_pred)
    if yt.shape != yp.shape or yt.size == 0:
        raise ValueError("y_true and y_pred must have identical non-empty shape")
    classes = np.unique(yt)
    recalls = [float(np.mean(yp[yt == c] == c)) for c in classes]
    return float(np.mean(recalls))


def cohen_kappa_score(y_true: np.ndarray, y_pred: np.ndarray) -> float:
    yt = np.asarray(y_true)
    yp = np.asarray(y_pred)
    if yt.shape != yp.shape or yt.size == 0:
        raise ValueError("y_true and y_pred must have identical non-empty shape")
    classes = np.unique(np.concatenate([yt, yp]))
    n = float(yt.size)
    p0 = float(np.mean(yt == yp))
    pe = sum(float(np.sum(yt == c)) * float(np.sum(yp == c)) for c in classes) / (n * n)
    if abs(1.0 - pe) < 1e-12:
        return 1.0
    return (p0 - pe) / (1.0 - pe)
