# Open-Source ADS1299 PCB Hardware Reference & Bench QA

This directory organizes open-source PCB reference documentation, error-proof assembly & bench Functional Circuit Test (FCT) SOPs, and hardware revision templates for **ADS1299-Core-SDK**.

## Contents

| File | Purpose |
|---|---|
| [`FACTORY_BENCH_FCT_SOP.md`](FACTORY_BENCH_FCT_SOP.md) | Frontline PCBA assembly & bench bring-up SOP: Pin-1 *Poka-Yoke* checks, 5-point pre-SPI multimeter verification (`VCAP1 ≈ 1.2 V`), quantitative PASS/FAIL limits, and `E01..E12` 30-second rework lookup |
| [`PRODUCT_RELEASE_POLICY.md`](PRODUCT_RELEASE_POLICY.md) | Engineering traceability, revision numbering, measured-vs-designed verification evidence, and open-hardware release checklist |
| [`SAFETY_AND_RESEARCH_USE.md`](SAFETY_AND_RESEARCH_USE.md) | Research/educational scope, electrical isolation responsibility, and non-medical-device boundaries |
| [`templates/HARDWARE_RELEASE_TEMPLATE.md`](templates/HARDWARE_RELEASE_TEMPLATE.md) | Markdown release record template for open-source ADS1299 board revisions |
| [`templates/hardware_release.schema.json`](templates/hardware_release.schema.json) | JSON Schema validating board revision metadata and bench acceptance metrics |

## Related Hardware & Verification Tools

- Machine-readable header pinout, power rails & reference BOM: [`../hardware/ads1299_core_module/`](../hardware/ads1299_core_module/)
- Multi-chip 8–64CH SPI timing, noise & RC calculator: [`../hardware/multi_ads1299/spi_timing_and_noise_calculator.py`](../hardware/multi_ads1299/spi_timing_and_noise_calculator.py)
- Automated `.bin` capture FCT acceptance grader: [`../pc_tools/python/fct_bench_runner.py`](../pc_tools/python/fct_bench_runner.py)

## Open-Hardware & Research-Use Notice

All hardware documentation, templates, and tools in this directory are published freely for **open-source research, education, prototyping, and engineering evaluation**. They do not constitute a certified clinical or medical device.
