# Hardware Accessories & Safety Isolation

Reference notes for electrodes, galvanic isolation, and mechanical backplanes used with ADS1299-Core-SDK research prototypes.

> **Research & Safety Notice**: ADS1299-Core-SDK is an open-source research and education toolkit, **not** a certified medical device. Whenever connecting electrodes to human subjects, always operate from **isolated battery power** and use **galvanic USB/SPI isolation** meeting IEC 60601-1 creepage/clearance requirements.

## Recommended Accessory Blocks

1. **Electrode Adapters**
   - Standard **1.5 mm touch-proof DIN 42802** header breakout for Ag/AgCl cup electrodes and EEG caps (10-20 / 10-10 montages; see [`brain_regions/eeg_electrode_systems/`](../../brain_regions/eeg_electrode_systems/)).
   - Active/dry-comb electrode adapter boards with high-input-impedance guarding (`> 1 GΩ`) and driven shields (`BIAS` guard ring).
2. **Galvanic Isolation**
   - **USB isolation**: `ADuM3160` / `ADuM4160` (Full-Speed 12 Mbps) + isolated DC-DC converter (`>= 2.5 kVrms`, low isolation capacitance `< 20 pF` to keep 50/60 Hz mains hum low).
   - **SPI digital isolation**: 4/6-channel digital isolators (`ISO7762`, `ADuM1401/1402`, `Si8662`) separating the analog ADS1299 domain from mains-connected MCU/FPGA/SBC hosts.
3. **Shielding & Enclosures**
   - Twisting or coaxial shielding of electrode leads connected to driven BIAS guard reduces 50/60 Hz common-mode interference.
   - Keep switching regulators, Wi-Fi/BLE antennas, and high-speed clock traces physically separated from the ADS1299 analog input header.
