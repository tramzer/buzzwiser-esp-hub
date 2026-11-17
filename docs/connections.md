# Connections and firmware pins

Read the table looking at the component side of the carrier. The square pad marks pin 1 on the single-row signal headers. On A1/A2 the square pad is L1, on the antenna end of the left row. Both rows are counted from the antenna toward USB.

| Reference | Connector | Signals in pin order, starting at pin 1 |
| --- | --- | --- |
| J1 | Solar, 5.08 mm terminal | GND, regulated +5 V (VSOLAR) |
| J2 | Single cell, 5.08 mm terminal | BATT−, VBAT |
| J7 | I²C | Switched 3V3, GND, SDA, SCL |
| J8 | UART0 | Switched 3V3, GPSRX, GPSTX, GND |
| J9 | UART2 | Switched 3V3, RX2, TX2, GND |
| J10 | GPS | GND, GPSRX, GPSTX, switched GPSVCC |
| J11 | HX711 breakout | GND, LOAD (data), HXCLK, switched 3V3 |
| J12 | JST XH hive harness, 2.50 mm | LRCL, MIC, CLK, switched 3V3, GND, SDA, SCL |
| J13 | Button | Switched 3V3, PAUSE, NC, GND |
| J14 | Voltage test | Switched 3V3, VBAT, VSOLAR |
| J17, J18 | Optional spare headers | All eight pads on each header are individually unwired |
| TP1, TP2, TP3, TP4 | Two-pin probe headers | TP1 is VIN, TP2 is GND, TP3 is VOUT, TP4 is GND. Each header duplicates its net on both pins. |

J15 has four rows. From the antenna end toward the terminal blocks, their signal pins are D25, D26, D27 and D14. Across a row, left to right, the pins are signal, switched 3V3 and GND. J16 uses the same column arrangement with D15 and D2. Its center column is always-on VOUT. Use 3.3 V peripherals throughout. For J10, connect the GPS transmitter to GPSRX and its receiver to GPSTX. Confirm the GPS breakout supports 3.3 V on its supply input.

For the included firmware, J10 supplies GPS power and J9 pin 2 receives GPS TX by default. J9 pin 3 transmits the readings to a 3.3 V serial adapter. [Wiring diagram and flashing steps](../firmware/README.md)

## Controller signals

| GPIO | Carrier net | Function |
| --- | --- | --- |
| 36 (VP) | VBADC | Battery ADC. With the divider enabled, cell voltage = 1.5 × measured pin voltage. |
| 33 | VBADC_EN | High enables Q6/Q3. Allow the 100 nF filter to settle before taking a reading. |
| 34 | VSADC | Solar ADC. VSOLAR = 3 × measured pin voltage. |
| 35, 32 | LOAD, HXCLK | HX711 data input and clock output |
| 12, 13 | GPIO_GPS, GPIO_SENSOR | Low enables the GPS and sensor rails, respectively. Both default on at reset. |
| 21, 22 | SDA, SCL | Sensor I²C bus. U3 uses address 0x44. Both pull-ups are 10 kΩ to switched 3V3. |
| 1, 3 | GPSTX, GPSRX | UART0 transmit and receive. J8 and J10 share these lines with the development board's serial interface. Use one active transmitter per receive line. |
| 17, 16 | TX2, RX2 | UART2 transmit and receive |
| 19, 18, 5 | CLK, MIC, LRCL | Hive audio clock, data and word select |
| 4 | PAUSE | Button input. Configure the input bias for the attached button. |
| 25, 26, 27, 14 | D25, D26, D27, D14 | J15 signals |
| 15, 2 | D15, D2 | J16 signals |

GPIO0 remains on the module's boot circuit. GPIO2, GPIO5, GPIO12 and GPIO15 also participate in reset strapping. Attached hardware should preserve the module's boot levels. Firmware should release sensor data lines when turning off the associated peripheral supply. [Espressif ESP32 data sheet](https://documentation.espressif.com/esp32_datasheet_en.pdf)
