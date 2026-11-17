# Revision A verification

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
| Print output | Four schematic sheets and three actual-size PCB sheets rendered and inspected. |

Read the [ERC report](electrical-rules.rpt) and [DRC and parity report](board-rules.rpt) for the checks and default KiCad severities. The minimum drawn track is 0.20 mm and the smallest drill is 0.30 mm. The order uses two 35 µm copper layers. Physical fit, charging and protection behavior, thermal rise, Wi-Fi load transients and RF performance remain to be measured on a prototype.
