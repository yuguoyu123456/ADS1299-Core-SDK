# Embedded C11 Streaming DSP & On-MCU BCI Primitives (`firmware/common/dsp/`)

Portable, **zero-malloc** C11 signal-processing and lightweight BCI inference building blocks shared across all 210 MCU/RISC-V targets and Linux SBCs.

## Features

- **`ads1299_spsc_ring_t`** — Lock-free Single-Producer Single-Consumer (SPSC) power-of-two ring buffer decoupling the `DRDY` interrupt handler from background packetization / DSP tasks with explicit `dropped` frame accounting.
- **`ads1299_biquad_t` & `ads1299_biquad_bank8_t`** — Direct-Form II Transposed IIR biquads with exact Audio-EQ/Butterworth design helpers for **50/60 Hz mains notch**, **bandpass**, **highpass**, and **lowpass** filtering across 8 channels in real time.
- **`ads1299_demod_fdr_div4_rms`** — Zero-trig synchronous 4-sample quadrature demodulator for TI ADS1299 `fDR / 4` (`62.5 Hz @ 250 SPS`) AC lead-off current injection; feeds directly into `ads1299_estimate_electrode_impedance_ohms()` in `firmware/core_driver/ads1299/`.
- **`ads1299_goertzel_power` & `ads1299_ssvep_goertzel_classify`** — Table-free single-bin Goertzel harmonic power and multi-target SSVEP frequency classifier (`fundamental + w2 * 2nd_harmonic`).
- **`ads1299_spatial_project` & `ads1299_linear_classify`** — Export CSP / xDAWN / TRCA spatial weights and Shrinkage-LDA linear weights trained in Python (`bci/`) and execute multi-class BCI inference in `< 5 µs` on Cortex-M4F / RISC-V FPU!
