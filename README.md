# Buzzwiser v3 ESP hub

The one-sheet KiCad drawing follows the supplied EasyEDA image, including its wiring and pin assignments. [View the source schematic](docs/as-drawn/AsDrawn.pdf) or [open the editable drawing](docs/as-drawn/AsDrawn.kicad_pro).

The routed **Revision A** PCB is a 100.00 × 96.00 mm two-layer ESP32 carrier for a solar-powered hive monitor. It adds a 3.3 V regulator and revises the battery-sense, charging and protection circuits. The manufacturing and assembly files correspond to this revision. [Design changes](docs/design-notes.md)

![Component-side fabrication artwork showing the controller sockets, terminal blocks and sensor headers](docs/pcb-top.png)

## Project files

| Use | File |
| --- | --- |
| Open the editable Revision A PCB project | [Buzzwiser.kicad_pro](hardware/Buzzwiser.kicad_pro) |
| Read the four-sheet Revision A schematic | [Schematic PDF](docs/schematic.pdf) |
| Order Revision A bare PCBs | [Gerbers and Excellon drills](fabrication/Buzzwiser-RevA-Gerbers.zip) |
| Print the assembly side and both copper layers at actual size | [1:1 board print](docs/board-print-1to1.pdf) |
| Order and assemble parts | [Bill of materials](assembly/BOM.csv) and [top SMT positions](assembly/positions-top.csv) |
| Publish this project and its earlier versions to GitHub | [Upload guide and version tags](docs/upload-to-github.md) |
| Run the ESP32 and sensors | [Flash, wiring and calibration guide](firmware/README.md) and [Arduino sketch](firmware/BuzzwiserHub/BuzzwiserHub.ino) |
| Look up connector pin numbers | [Header and GPIO assignments](docs/connections.md) |
| Compare against the original | [As-drawn KiCad schematic](docs/as-drawn/AsDrawn.kicad_sch), [source image](docs/reference-easyeda.jpg), [design changes](docs/design-notes.md) and [pin-by-pin map](assembly/pin-map.csv) |
| Review the release checks | [Verification](checks/verification.md) |
| Review the firmware corrections and repeat the tests | [2026-11-17 review](checks/review-2026-11-17.md) and [test instructions](firmware/README.md#6-repeat-the-software-checks) |

## PCB order

Upload the fabrication ZIP directly to the board house. Specify two-layer FR-4, 1.6 mm finished thickness, 1 oz copper on each side, green solder mask, white top legend and ENIG finish. The ZIP includes the board profile, both copper, mask, legend and paste layers, the Gerber job file, and separate plated and non-plated drill files. The back legend and paste layers are empty. The [IPC-D-356 electrical test file](fabrication/Buzzwiser.d356) is available separately.

For assembly, use the BOM's **Fit** rows. The placement CSV contains the 44 fitted surface-mount references, all on the top side. Its origin matches the lower-left corner of the Gerbers, in millimeters, with X right and Y up. Solder the terminals, headers, regulator and ESP32 socket strips by hand or as a secondary assembly operation. For a paper fit check, print at **Actual size / 100%** and measure the 50 mm calibration line.

## Power and first prototype

1. Fit the **Pololu S7V8F3, item 2122**, at A3 with its components facing up. Its VOUT, GND, VIN and SHDN connections line up with the carrier markings **3V3, G, IN, EN**. Leave the ESP32 and external peripherals out for the first power check. [Pololu regulator and pinout](https://www.pololu.com/product/2122/)
2. Apply a current-limited **regulated 5 V** source at J1, pin 2 positive and pin 1 ground, with the cell disconnected. A panel with a higher open-circuit voltage needs upstream regulation. Verify approximately 3.3 V between TP3 and TP4. Both pins of each individual TP header carry the same net. [UMW TP4056 data sheet](https://www.umw-ic.com/static/pdf/1c10411cf0937f9f813d2f3f7dea7cda.pdf)
3. J2 accepts **one rechargeable 4.2 V Li-ion/LiPo cell**, pin 1 cell negative and pin 2 positive. BATT− is on the cell side of the protection MOSFETs. Keep it separate from system GND. The 10 kΩ programming resistor sets approximately 120 mA charge current. TEMP is grounded, so the board does not sense cell temperature. Confirm the selected cell's permitted charging current and temperature range. [Charger](https://www.umw-ic.com/static/pdf/1c10411cf0937f9f813d2f3f7dea7cda.pdf) · [Protection controller](https://www.ic-fortune.com/upload/Download/DW01A-DS-12_EN.pdf)
4. Check the regulated rail during source handover and a representative radio-plus-peripheral load. Verify charge termination, cutoff and recovery with a cell simulator or suitable battery test equipment before unattended battery operation. The KiCad and CAM checks passed. Hardware operation and thermal performance still require a physical prototype.
5. The standard build uses the **Espressif ESP32-DevKitC-32E** at A1. Insert it with the antenna toward the marked board edge. Fit one controller. For USB programming, lift the module from the carrier and power it from USB alone. [Espressif board and powering instructions](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html)

## Editing and releases

Open the project with KiCad 10 and its standard symbol and footprint libraries. The project includes the custom symbols and footprints in the hardware directory. Save the schematic and PCB after edits. From the repository root run the following command to rerun ERC and DRC, check schematic parity and regenerate the manufacturing archive, placement CSV and electrical test file.

```sh
python3 tools/export_fabrication.py
```

Set `KICAD_CLI` if the executable is outside the usual path. The project also opens directly from an extracted repository ZIP. [Upload the complete project to GitHub](docs/upload-to-github.md) for access from another device.
