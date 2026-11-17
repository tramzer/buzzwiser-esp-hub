# Run the Buzzwiser ESP32 and sensors

The sketch runs on the classic **ESP32-DevKitC-32E (ESP32-WROOM-32E)** fitted to the Revision A carrier. Every five seconds it sends a line of JSON with sensor readings over serial. You can start with the onboard SHT35A temperature and humidity sensor, then add the load cell, GPS and microphone individually. [Arduino sketch](BuzzwiserHub/BuzzwiserHub.ino) · [Settings you can change](BuzzwiserHub/Settings.h) · [Carrier pinout](../docs/connections.md)

## 1. Install Arduino IDE and ESP32 support

1. Install **Arduino IDE 2** on your computer. [Arduino IDE downloads](https://www.arduino.cc/en/software/)
2. Open **Arduino IDE → Settings** on macOS or **File → Preferences** on Windows. In **Additional boards manager URLs**, add the following line. If other URLs are already present, add this as another entry. [Espressif installation instructions](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

3. Open **Boards Manager** in the left sidebar, search for **esp32**, and install **esp32 by Espressif Systems**, version **3.3.12**. Under **Tools → Board → esp32**, select **ESP32 Dev Module**. This is the classic ESP32 target for the WROOM-32E on A1.
4. Open **Library Manager**. Install **Adafruit SHT31 Library** by Adafruit, version **2.2.2**, and accept **Install all** when asked about dependencies. The build used **Adafruit BusIO 1.17.4**. Install **TinyGPSPlus** by Mikal Hart, version **1.0.3**. The HX711 reader is in the sketch. The I²S driver comes with the ESP32 board package. [SHT3x library](https://github.com/adafruit/Adafruit_SHT31) · [TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus)

## 2. Flash the removable ESP32

1. Extract the project ZIP. In Arduino IDE choose **File → Open** and select `firmware/BuzzwiserHub/BuzzwiserHub.ino`. Keep `Settings.h`, `Sensors.h` and `Sensors.cpp` in that same folder.
2. Disconnect the carrier's solar input and battery, lift the ESP32 module out of the sockets, then plug the module into your computer using a **USB data cable**. USB alone powers the module during programming. The assembled carrier also feeds the module's 3V3 pin, and Espressif specifies one power source at a time. [DevKitC V4 power options](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html#power-supply-options)
3. Under **Tools → Port**, choose the port that appeared when you plugged in the module. Click **Verify** (checkmark), then **Upload** (right arrow). If uploading pauses at `Connecting…`, hold the module's **BOOT** button through the start of writing, then release it. [Espressif upload troubleshooting](https://docs.espressif.com/projects/arduino-esp32/en/latest/troubleshooting.html)
4. Open **Serial Monitor**, set **115200 baud**, and press **EN** once. With the default settings you should see a startup message followed by a JSON line about every five seconds. On the loose module the sensor headers and ADC dividers are disconnected. Read the actual sensor values after installing it on the powered carrier.
5. Unplug USB. With the carrier unpowered, reinsert the module in A1 with the antenna toward the marked antenna edge. Connect any peripherals while power is off. Complete the carrier's power checks and start it from its own supply. [Carrier power and first-prototype checks](../README.md#power-and-first-prototype)

## 3. See the readings on the assembled board

Use a **3.3 V logic USB-to-UART adapter** plugged into your computer. The carrier supplies its own power. Connect these two wires to listen, then select the adapter's port in Serial Monitor at **9600 baud, 8N1**. Leave adapter VCC and TX disconnected.

| Carrier | USB-to-UART adapter |
| --- | --- |
| J9 pin 3 (TX2, GPIO17) | RX |
| J9 pin 4 (GND) | GND |

A record contains `temperature_c`, `humidity_pct`, `battery_v`, `solar_v`, `hx711_counts`, `mass_kg`, `gps`, `latitude_deg`, `longitude_deg` and `mic_rms_fs`. Disabled measurements and detected read failures appear as `null`. Unconnected ADC inputs can float, and an active I²S receiver cannot prove that a microphone is connected. Voltage readings are estimates from the resistor dividers. Compare them to a meter at the board for your first setup. Reports use a 512-byte transmit buffer to keep the slow serial link from holding up sensor polling. [Espressif ADC measurements](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html)

## 4. Connect each sensor

**Temperature and humidity.** U3 is already on the carrier. GPIO13 enables its supply, and the sketch reads I²C address `0x44` using SDA on GPIO21 and SCL on GPIO22. If both readings stay `null`, check for 3.3 V between J7 pins 1 and 2, then check the I²C solder joints. The sketch retries the sensor each reporting interval. [Sensirion SHT3xA data sheet](https://sensirion.com/media/documents/68C84E66/63A5A3C9/Datasheet_SHT3xA_DIS.pdf)

**Load cell.** Use a 3.3 V-compatible HX711 breakout and connect the load cell's excitation pair to E+/E− and signal pair to A+/A− according to the cell's data sheet. Wire the breakout to J11 as shown. The sketch resets the HX711 at startup with an 80 µs high clock pulse, then averages valid channel A readings at gain 128 over each report interval. This also restores the converter's serial state when only the ESP32 has restarted. GPIO35 has no internal pull-up. For repeatable unplugged-module detection, a 10 kΩ pull-up between J11 pins 2 and 4 gives the data pin a defined idle level. If no load cell is fitted, you can set `loadCellEnabled = false`. [AVIA HX711 data sheet](https://cdn.sparkfun.com/assets/b/f/5/a/e/hx711F_EN.pdf)

| J11 | HX711 breakout |
| --- | --- |
| 1 (GND) | GND |
| 2 (LOAD, GPIO35) | DOUT / DT |
| 3 (HXCLK, GPIO32) | PD_SCK / SCK |
| 4 (switched 3V3) | 3.3 V supply and logic supply as required by the breakout |

**GPS.** The default wiring uses J10 for power and J9 for data. J10's data pins share UART0 with the DevKit's USB-UART bridge. Using J9 for the receiver's TX avoids two transmitters driving GPIO3. Use an NMEA GPS breakout rated for 3.3 V power and logic, configured for **9600 baud**. This sketch only needs the GPS transmitter. [u-blox NEO-6 default serial settings](https://content.u-blox.com/sites/default/files/products/documents/NEO-6_DataSheet_%28GPS.G6-HW-09005%29.pdf)

```text
GPS VCC  ───────────── J10 pin 4  GPSVCC
GPS GND  ───────────── J10 pin 1  GND
GPS TX   ────────────► J9  pin 2  RX2 / GPIO16
GPS RX                 leave open

J9 pin 3  TX2/GPIO17 ─► USB-to-UART adapter RX
J9 pin 4  GND        ── USB-to-UART adapter GND
```

Give the GPS antenna a clear view of the sky. `no_nmea` means the ESP32 has received no checksum-valid sentence within three seconds. Check GPS TX, ground and baud first. `no_fix` means sentences are arriving but usable coordinates are unavailable. `fix` includes latitude and longitude updated within three seconds. The latest received GP/GN RMC status or GGA quality determines fix validity; an RMC void status or GGA quality of zero clears it immediately, and coordinates become `null`. If the receiver uses another baud rate, change `gpsBaud` in `Settings.h` and use the same baud on the J9 monitor.

If your hardware already routes GPS TX through J10 pin 2, first verify that the USB-UART bridge's TX output is electrically isolated from GPIO3. Then set `gpsUsesJ10Data = true` and reflash. In this mode J9 pin 3 carries all application reports, and the board's USB console is disabled by the sketch. Use the default split wiring on the stock DevKitC when the bridge has not been isolated.

**Optional hive microphone.** The drawing labels an I²S interface but gives no microphone part number. The implemented mode supports a **3.3 V Philips-format I²S microphone with 24-bit left-aligned audio in 32-bit slots**. Connect J12 pin 1 to WS/LRCLK, pin 2 to mic SD/DOUT, pin 3 to BCLK/SCK, pin 4 to VDD and pin 5 to GND. Select the mic's channel with its L/R strap. Set `microphoneEnabled = true` and set `microphoneUsesRightSlot` to match. Reflash. `mic_rms_fs` gives the relative sound level sampled at 16 kHz after removing DC. It has no acoustic SPL calibration. [Espressif I²S formats and slots](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/i2s.html)

**Button and voltage inputs.** An optional normally open button between J13 pins 2 and 4 pauses the periodic reports while held. On Revision A, GPIO33 goes high briefly to measure the battery on GPIO36. The sketch multiplies the battery ADC reading by 1.5 and the solar reading on GPIO34 by 3 to reverse the board's dividers. If your physical hardware follows the original one-sheet drawing, set `revisionABatterySense = false` and verify its remaining pinout and regulated supply before use. That drawing places the enable on GPIO39, which can only read an input. With this setting the firmware leaves the enable alone and reports `battery_v` as `null`. [Carrier pin assignments](../docs/connections.md)

## 5. Calibrate the load cell in kilograms

1. Mount the load cell and leave the platform empty. Watch several stable `hx711_counts` readings and record their average as **empty counts**.
2. Place a known mass on the platform. Record the stable average as **loaded counts**.
3. Calculate **counts per kilogram = (loaded counts − empty counts) / known mass in kg**. An illustrative example with 420,000 counts empty and 540,000 counts under a 2 kg mass gives (540,000 − 420,000) / 2 = 60,000 counts/kg. Keep the sign when your counts decrease under load.
4. Enter your own values in `Settings.h` as `emptyScaleCounts` and `countsPerKg`, then repeat the flash steps. The sketch reports `mass_kg` from (new counts − empty counts) / counts per kilogram. Until you set a calibration factor it reports raw counts and leaves kilograms `null`.
5. Remove the mass and check that the reading returns close to zero. Try a second known mass as an independent check.

This is a local serial monitor for bringing up the hardware. Physical sensor accuracy, the GPS fix, and microphone operation require a populated board and peripherals.

## 6. Repeat the software checks

The checked package includes 16 host regression cases run across four configurations, plus a runner that can compile those configurations for the real ESP32. The runner changes settings only in temporary copies. It does not flash a board.

From the repository root, with Arduino CLI and the versions listed in section 1 installed:

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.12 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install "Adafruit SHT31 Library@2.2.2" "Adafruit BusIO@1.17.4" "TinyGPSPlus@1.0.3"
arduino-cli compile --fqbn esp32:esp32:esp32 --warnings all firmware/BuzzwiserHub
```

To run all host cases and all four ESP32 builds together:

```sh
python3 tools/check_firmware.py --tinygps /path/to/Arduino/libraries/TinyGPSPlus/src --arduino-cli arduino-cli
```

Replace `/path/to/Arduino/libraries/TinyGPSPlus/src` with the actual installed library directory. Host tests require Python 3.9+ and a C++17 compiler such as Clang or GCC. They use the real TinyGPSPlus parser and the actual sketch and sensor code, with simulated hardware drivers. Address and undefined-behavior sanitizers are enabled by default; use `--no-sanitize` if the host compiler does not support them. Use `--cxx` to select a compiler, or `--config-file` for a separate Arduino CLI configuration. For board builds without host tests, use `--skip-native --arduino-cli arduino-cli` and omit `--tinygps`.

See the [dated review](../checks/review-2026-11-17.md) for results and the limits of simulation.
