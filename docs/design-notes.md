# Reconstruction notes

The supplied image is the electrical reference. Board outline, component positions, connector series, row spacing, copper routing and mechanical hole positions were selected for this carrier. The source drawing names the board “Buzzwiser v3”. Revision A identifies this KiCad reconstruction. The [as-drawn KiCad schematic](as-drawn/AsDrawn.kicad_sch) preserves the source connections, including the open VIN-to-VOUT path and the GPIO39 assignment. It has no footprint assignments. The matching source symbol library is beside it. The [original image](reference-easyeda.jpg) and [revision A reference-to-pad map](../assembly/pin-map.csv) are also included.

| Source feature | Revision A implementation |
| --- | --- |
| VIN and VOUT appear at test points with no converter shown. | A3 is a Pololu 2122 fixed 3.3 V buck-boost, powered from VIN. VOUT feeds the ESP32 3V3 pin and the two peripheral supply switches. Its SHDN input uses the module's internal pull-up. C15 supplies local input bulk capacitance. |
| ESP19L/R are named for 19 pins but each drawing shows only 15 connections. | A1 uses the manufacturer's 38-pin DevKitC V4 pinout. The carrier leaves IO0, unused GPIOs, flash pins, EN and 5V open. D2 and D15 go to IO2 and IO15. GPIO9, labelled SD2 on the module, is unused. |
| ESP15L/R show a 30-pin development board with a different supply pin position. | A2 preserves that option on its own socket. Both footprints use 25.40 mm center-to-center spacing and 2.54 mm pitch. A2 and its socket strips are DNP in the standard build. |
| VBADC_EN lands on VN / GPIO39. The drawn P-channel gate is referenced directly to a 3.3 V GPIO. | GPIO39 is input-only. A1 and A2 use GPIO33 for VBADC_EN. Q6 and R12 drive Q3's gate between ground and VBAT, so a charged cell cannot hold the switch partially on when disabled. Firmware drives GPIO33 **high to sample**. R11 holds the divider off during reset. |
| The source labels the charger HTP4056 and draws pin 8 tied to VSOLAR. | U1 is the 4.2 V UMW TP4056 in ESOP-8. Pin 8 is CE and is high whenever the input is present. The exposed pad is grounded. C14 adds 10 µF at the input. R2 retains the original 10 kΩ value. |
| The DW01 decoupling capacitor returns to the protected system ground. | C3 returns directly to U2 VSS on BATT−, so the controller retains its local bypass when the protection pair opens. The CS resistor still connects to system GND. FS8205A pads 1 and 8 are internally common drain connections and have no external traces, as drawn. |
| FQP27P06 links the battery to VIN when solar is absent. | Q1 preserves the original TO-220 footprint as a DNP alternative. The standard build uses Q7, a DMG2305UXQ-7 with on-resistance specified at cell-level gate drive. Both footprints have the same gate, source and drain nets. |
| The nets include SLC, HXCLK and LRCL. Some names look like component values. | SLC is normalized to SCL. HXCLK and LRCL are retained. Conventional KiCad reference designators are assigned to every part. The source's unwired U1/U2 8-pin rows are J17/J18, both DNP, with each hole electrically isolated. |
| Connector families and the PCB dimensions are absent. | J1/J2 are 5.08 mm Phoenix MKDS terminals. The hive harness is a seven-pin JST XH, 2.50 mm. Other I/O headers use 2.54 mm pitch. J15/J16 combine the source's S, V and G columns into triple-row headers. |

The waveform probe marks on GPIO_SENS, GPIO_GPS, 3V3, GPS3V3 and GND are measurement annotations in the source. The physical two-pin TP headers are included on the PCB.

## Manufacturer references

- The primary module uses the WROOM-32E DevKitC pin order and 25.40 mm row spacing. [Espressif pin assignments](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html) · [Mechanical drawing](https://dl.espressif.com/dl/schematics/esp32_devkitc_v4_dimensions.pdf)
- A3 follows the **top view** with its pin row at the lower edge. Left to right the carrier pads are VOUT, GND, VIN and SHDN. [Pololu mechanical drawing](https://www.pololu.com/file/0J1442/s7v8x-step-up-step-down-voltage-regulator-dimensions.pdf)
- The charger package, programmed current and cell-protection connections follow the selected devices. [UMW TP4056](https://www.umw-ic.com/static/pdf/1c10411cf0937f9f813d2f3f7dea7cda.pdf) · [Fortune DW01A](https://www.ic-fortune.com/upload/Download/DW01A-DS-12_EN.pdf) · [Fortune FS8205A](https://www.ic-fortune.com/upload/Download/FS8205A-DS-12_EN.pdf)
- The FET selection and SHT35A land pattern use the package data. [DMG2305UXQ](https://www.diodes.com/datasheet/download/DMG2305UXQ.pdf) · [FQP27P06](https://www.onsemi.com/pdf/datasheet/fqp27p06-d.pdf) · [Sensirion SHT3xA-DIS](https://sensirion.com/media/documents/68C84E66/63A5A3C9/Datasheet_SHT3xA_DIS.pdf)
