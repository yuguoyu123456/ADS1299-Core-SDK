"""Extended multi-paradigm BCI tests covering held-out generalization, CAR-safe CSP,
FilterBankCSP, multi-class RegularizedLDA + C weight export, xDAWN P300, Wolpaw ITR,
Cohen's kappa, RingBuffer chunk streaming, and CausalSOSFilter.
"""

from __future__ import annotations

import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "bci" / "ssvep"))
sys.path.insert(0, str(ROOT / "bci" / "motor_imagery"))
sys.path.insert(0, str(ROOT / "bci" / "p300"))
sys.path.insert(0, str(ROOT / "bci" / "online"))
sys.path.insert(0, str(ROOT / "bci" / "common_methods"))
sys.path.insert(0, str(ROOT / "bci" / "common_methods" / "classification"))
sys.path.insert(0, str(ROOT / "bci" / "common_methods" / "riemannian"))

from csp_baseline import FilterBankCSP, fit_csp, transform_csp  # noqa: E402
from erd_ers import erd_ers  # noqa: E402
from fbcca_baseline import predict_fbcca  # noqa: E402
from lda_baseline import RegularizedLDA  # noqa: E402
from logeuclidean_baseline import covariance_matrices, logeuclidean_features  # noqa: E402
from metrics import balanced_accuracy_score, cohen_kappa_score, itr_bits_per_minute, itr_bits_per_trial  # noqa: E402
from ring_buffer import CausalSOSFilter, RingBuffer  # noqa: E402
from xdawn_baseline import fit_xdawn, transform_xdawn_features  # noqa: E402

fs = 250.0
rng = np.random.default_rng(12)

# 1. FBCCA clean 12-Hz synthetic SSVEP identification.
t = np.arange(int(3 * fs)) / fs
eeg = np.column_stack(
    [
        10 * np.sin(2 * np.pi * 12 * t) + 3 * np.sin(2 * np.pi * 24 * t) + rng.normal(0, 1, len(t)),
        8 * np.sin(2 * np.pi * 12 * t + 0.4) + 2 * np.sin(2 * np.pi * 24 * t) + rng.normal(0, 1, len(t)),
    ]
)
label, _ = predict_fbcca(eeg, fs, [8, 10, 12, 15])
assert label == 12.0

# 2. ERD/ERS output shape and finiteness.
times = np.arange(-2.0, 3.0, 1 / fs)
epochs = rng.normal(0, 1, (6, len(times), 4))
percent, mean_percent = erd_ers(epochs, fs, times, band=(8, 13), baseline=(-1.5, -0.5))
assert percent.shape == epochs.shape
assert mean_percent.shape == epochs.shape[1:]
assert np.all(np.isfinite(mean_percent))

# 3. Held-out Log-Euclidean covariance features + binary & 3-class RegularizedLDA.
a = rng.normal(0, 1, (24, 4, 250))
b = rng.normal(0, 1, (24, 4, 250))
a[:, 0, :] *= 2.2
b[:, 3, :] *= 2.2
train_x = np.concatenate([a[:16], b[:16]], axis=0)
test_x = np.concatenate([a[16:], b[16:]], axis=0)
train_y = np.array([0] * 16 + [1] * 16)
test_y = np.array([0] * 8 + [1] * 8)

clf = RegularizedLDA(0.2).fit(logeuclidean_features(covariance_matrices(train_x)), train_y)
test_feat = logeuclidean_features(covariance_matrices(test_x))
pred = clf.predict(test_feat)
proba = clf.predict_proba(test_feat)
assert proba.shape == (16, 2) and np.allclose(np.sum(proba, axis=1), 1.0)
assert balanced_accuracy_score(test_y, pred) >= 0.85
assert cohen_kappa_score(test_y, pred) >= 0.70

# Multi-class (K=3), 1-D single-sample predict, + C11 flat linear weight export check
x3 = np.vstack(
    [
        rng.normal([-3.0, 0.0], 0.5, (30, 2)),
        rng.normal([3.0, 0.0], 0.5, (30, 2)),
        rng.normal([0.0, 3.5], 0.5, (30, 2)),
    ]
)
y3 = np.array([0] * 30 + [1] * 30 + [2] * 30)
lda3 = RegularizedLDA(0.1).fit(x3[::2], y3[::2])
pred3 = lda3.predict(x3[1::2])
assert balanced_accuracy_score(y3[1::2], pred3) > 0.95
assert lda3.predict(x3[1]) == pred3[0]
w_c, b_c = lda3.export_c_linear_weights()
assert w_c.shape == (6,) and b_c.shape == (3,)
c_scores = x3[1::2] @ w_c.reshape(3, 2).T + b_c
assert np.array_equal(lda3.classes_[np.argmax(c_scores, axis=1)], pred3)

# 4. CAR-safe CSP (rank-deficient covariance) + NTC/NCT auto-detection + FilterBankCSP.
t_mi = np.arange(500) / fs
mi_epochs_ntc = []
mi_labels = []
for cls in (0, 1):
    for _ in range(16):
        raw = rng.normal(0, 0.8, (500, 8))
        carrier = np.sin(2 * np.pi * (11.0 if cls == 0 else 20.0) * t_mi)
        ch_boost = 1 if cls == 0 else 6
        raw[:, ch_boost] += 3.0 * carrier
        # Apply Common Average Reference (makes channel covariance rank 7 < 8!)
        raw -= np.mean(raw, axis=1, keepdims=True)
        mi_epochs_ntc.append(raw)
        mi_labels.append(cls)
mi_epochs_ntc = np.asarray(mi_epochs_ntc)
mi_labels = np.asarray(mi_labels)

tr_idx = np.array([i for i in range(32) if i % 4 != 3])
te_idx = np.array([i for i in range(32) if i % 4 == 3])
tr_x, tr_y = mi_epochs_ntc[tr_idx], mi_labels[tr_idx]
te_x, te_y = mi_epochs_ntc[te_idx], mi_labels[te_idx]
w_csp = fit_csp(tr_x[tr_y == 0], tr_x[tr_y == 1], n_pairs=2)
assert w_csp.shape == (4, 8) and np.all(np.isfinite(w_csp))
f_tr = transform_csp(tr_x, w_csp)
f_te = transform_csp(te_x, w_csp)
assert RegularizedLDA(0.1).fit(f_tr, tr_y).predict(f_te).shape == (len(te_idx),)

fbcsp = FilterBankCSP(fs=fs, bands=((8.0, 14.0), (16.0, 26.0)), n_pairs=2, n_selected=6).fit(tr_x, tr_y)
fb_tr = fbcsp.transform(tr_x)
fb_te = fbcsp.transform(te_x)
fb_pred = RegularizedLDA(0.15).fit(fb_tr, tr_y).predict(fb_te)
assert balanced_accuracy_score(te_y, fb_pred) >= 0.85

# 5. xDAWN P300 spatial filter + decimated spatio-temporal ERP classification.
t_erp = np.arange(200) / fs
p300_x = rng.normal(0, 1.2, (60, 200, 6))
p300_y = np.array([1 if i % 5 == 0 else 0 for i in range(60)])
bump = 3.5 * np.exp(-0.5 * ((t_erp - 0.32) / 0.045) ** 2)
for idx in np.flatnonzero(p300_y == 1):
    p300_x[idx, :, 2] += bump
    p300_x[idx, :, 3] += 0.8 * bump

w_xd = fit_xdawn(p300_x[:40], p300_y[:40], n_components=2)
xd_tr = transform_xdawn_features(p300_x[:40], w_xd, decimate=5)
xd_te = transform_xdawn_features(p300_x[40:], w_xd, decimate=5)
xd_pred = RegularizedLDA(0.2).fit(xd_tr, p300_y[:40]).predict(xd_te)
assert balanced_accuracy_score(p300_y[40:], xd_pred) >= 0.85

# 6. Wolpaw ITR invariants + RingBuffer.extend + CausalSOSFilter streaming parity.
assert abs(itr_bits_per_trial(4, 1.0) - 2.0) < 1e-12
assert abs(itr_bits_per_minute(4, 1.0, 2.0) - 60.0) < 1e-12
assert itr_bits_per_trial(4, 0.25) == 0.0

rb = RingBuffer(samples=10, channels=3)
rb.append(np.array([1.0, 2.0, 3.0]), sequence=10)
rb.append(np.array([4.0, 5.0, 6.0]), sequence=12)  # 1 gap
assert rb.sequence_gaps == 1
chunk = np.arange(24, dtype=float).reshape(8, 3)
rb.extend(chunk)
assert rb.latest(8).shape == (8, 3) and np.allclose(rb.latest(8), chunk)
big = np.arange(36, dtype=float).reshape(12, 3)
rb.extend(big)
assert np.allclose(rb.latest(), big[-10:])

sos_a = CausalSOSFilter(fs=250.0, channels=2, mains_hz=50.0)
sos_b = CausalSOSFilter(fs=250.0, channels=2, mains_hz=50.0)
sig_in = rng.normal(0, 10.0, (120, 2))
full_out = sos_a.process(sig_in)
chunk_out = np.vstack([sos_b.process(sig_in[i : i + 17]) for i in range(0, 120, 17)])
assert np.allclose(full_out, chunk_out, atol=1e-10)

print("extended BCI multi-paradigm regression tests passed")
