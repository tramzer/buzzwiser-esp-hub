# Verification

## Current recheck - 2026-11-17

The corrected firmware, test cases, toolchain versions, build results, and physical validation limits are documented in the [dated review](review-2026-11-17.md). All four corrected ESP32 configurations compile successfully, and the corrected code passes 64 native cases across those settings variants. KiCad 10.0.8 again reported zero ERC, DRC, unconnected-pad, or schematic-parity issues, and the complete fabrication exporter ran successfully. The package includes fresh rule reports and regenerated CAM outputs; CAM content differs from the supplied release only in creation timestamps.

Use the [repeatable software checks](../firmware/README.md#6-repeat-the-software-checks) for this package. The native tests simulate hardware drivers; physical operation still needs a populated board.

## Original release record - 2026-11-12

The table below preserves the incoming release's verification record. For tests independently repeated in this review and the corrected firmware's sizes, use the dated review above. The original source-transcription, Gerber-pad, and individual drill-coordinate comparisons below were not repeated separately.

| Check | Result |
| --- | --- |
| One-sheet source transcription | All 247 pins across 66 components matched the source pin table in a KiCad XML netlist comparison, including named nets, internal connections and open pins. |
| KiCad 10.0.8 electrical rules | 0 errors, 0 warnings on four schematic sheets |
| KiCad PCB design rules, with zone refill | 0 violations and 0 unconnected pads |
| Schematic-to-PCB parity | 0 footprint or connectivity discrepancies |
| Reconstructed netlist | 66 schematic components, 272 pin assignments and 42 connected signal or power nets. Pins explicitly marked NC were checked separately. |
| Gerber geometry | The four perimeter segments close a 100.00 × 96.00 mm rectangle. Both copper layers include filled regions. |
| Gerber pad metadata | All 272 named pads match their KiCad pin coordinates and net assignments in top-copper X2 attributes. |
| Excellon registration | 240 plated and 4 non-plated drill hits match KiCad coordinates and diameters to the drill file precision. The plated count includes 85 vias. |
| Assembly data | All 44 fitted SMT references match the top-side centroid file, including position and rotation. |
| ESP32 firmware | The default sketch compiled with Arduino CLI 1.6.0 and Espressif Arduino-ESP32 3.3.12 for the classic ESP32. It used 317,624 bytes of program storage. A second build enabled the right-slot I²S microphone, calibrated scale and J10 GPS input with the Revision A battery sense disabled. |
| Firmware logic | Simulated inputs exercised temperature/humidity disconnect and recovery, HX711 signed counts and saturation, scale conversion, divider ratios, NMEA checksums and fix loss, microphone sample processing, button pause and JSON output. Physical measurements still require a populated board. |
| Print output | Four schematic sheets and three actual-size PCB sheets rendered and inspected. |

Read the [ERC report](electrical-rules.rpt) and [DRC and parity report](board-rules.rpt) for the checks and default KiCad severities. The minimum drawn track is 0.20 mm and the smallest drill is 0.30 mm. The order uses two 35 µm copper layers. Physical fit, charging and protection behavior, thermal rise, Wi-Fi load transients and RF performance remain to be measured on a prototype.
