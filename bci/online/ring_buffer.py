"""Fixed-size ring buffer and stateful causal SOS filter for real-time online BCI."""

from __future__ import annotations

import numpy as np
from scipy import signal


class RingBuffer:
    """Zero-allocation circular sample buffer supporting both single-sample and chunk updates."""

    def __init__(self, samples: int, channels: int):
        if samples <= 0 or channels <= 0:
            raise ValueError("samples and channels must be positive")
        self.data = np.zeros((int(samples), int(channels)), dtype=float)
        self.write_index = 0
        self.count = 0
        self.sequence_gaps = 0
        self._last_seq: int | None = None

    @property
    def capacity(self) -> int:
        return int(self.data.shape[0])

    @property
    def channels(self) -> int:
        return int(self.data.shape[1])

    def observe_sequence(self, sequence: int) -> None:
        seq32 = int(sequence) & 0xFFFFFFFF
        if self._last_seq is not None and seq32 != ((self._last_seq + 1) & 0xFFFFFFFF):
            self.sequence_gaps += 1
        self._last_seq = seq32

    def append(self, sample: np.ndarray, *, sequence: int | None = None) -> None:
        arr = np.asarray(sample, dtype=float)
        if arr.shape != (self.channels,):
            raise ValueError("sample channel count mismatch")
        if sequence is not None:
            self.observe_sequence(sequence)
        self.data[self.write_index] = arr
        self.write_index = (self.write_index + 1) % self.capacity
        self.count = min(self.count + 1, self.capacity)

    def extend(self, chunk: np.ndarray) -> None:
        """Append a ``(k, channels)`` batch without Python per-sample loops."""
        arr = np.asarray(chunk, dtype=float)
        if arr.ndim == 1:
            self.append(arr)
            return
        if arr.ndim != 2 or arr.shape[1] != self.channels:
            raise ValueError("chunk must be shaped (n_samples, channels)")
        k = arr.shape[0]
        if k == 0:
            return
        if k >= self.capacity:
            self.data[:] = arr[-self.capacity :]
            self.write_index = 0
            self.count = self.capacity
            return
        first = min(k, self.capacity - self.write_index)
        self.data[self.write_index : self.write_index + first] = arr[:first]
        rem = k - first
        if rem > 0:
            self.data[:rem] = arr[first:]
        self.write_index = (self.write_index + k) % self.capacity
        self.count = min(self.count + k, self.capacity)

    def latest(self, n: int | None = None) -> np.ndarray:
        if n is None:
            n = self.count
        n = min(int(n), self.count)
        if n <= 0:
            return np.empty((0, self.channels), dtype=float)
        idx = (self.write_index - n + np.arange(n)) % self.capacity
        return self.data[idx].copy()


class CausalSOSFilter:
    """Stateful causal IIR filter bank (notch + bandpass) for online streaming frames."""

    def __init__(
        self,
        fs: float,
        channels: int,
        *,
        low_hz: float = 1.0,
        high_hz: float = 40.0,
        mains_hz: float | None = 50.0,
        notch_q: float = 25.0,
        order: int = 4,
    ) -> None:
        if fs <= 0 or channels <= 0:
            raise ValueError("fs and channels must be positive")
        stages = []
        if mains_hz is not None and 0.0 < mains_hz < 0.5 * fs:
            b_n, a_n = signal.iirnotch(mains_hz, notch_q, fs=fs)
            stages.append(signal.tf2sos(b_n, a_n))
        stages.append(signal.butter(order, [low_hz, high_hz], btype="bandpass", fs=fs, output="sos"))
        self.sos = np.vstack(stages)
        # zi shape: (n_sections, 2, channels)
        base_zi = signal.sosfilt_zi(self.sos)
        self.zi = np.repeat(base_zi[:, :, None], int(channels), axis=2) * 0.0
        self.channels = int(channels)

    def reset(self) -> None:
        self.zi.fill(0.0)

    def process(self, chunk: np.ndarray) -> np.ndarray:
        arr = np.asarray(chunk, dtype=float)
        single = arr.ndim == 1
        if single:
            arr = arr[None, :]
        if arr.ndim != 2 or arr.shape[1] != self.channels:
            raise ValueError("chunk shape mismatch in CausalSOSFilter.process")
        out, self.zi = signal.sosfilt(self.sos, arr, axis=0, zi=self.zi)
        return out[0] if single else out
