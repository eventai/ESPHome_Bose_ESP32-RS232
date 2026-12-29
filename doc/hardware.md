# Wiring the Bose AV35

Use a 3.3 V MAX3232 transceiver and a straight-through 3.5 mm TRS cable. The ESP32 UART uses logic levels. Connecting a console RS-232 output directly to an ESP32 pin can damage the chip. Disconnect power before wiring or checking continuity.

## Reference board

| Direction | ESP32 | MAX3232ESE (16-pin) | Console plug |
| --- | --- | --- | --- |
| Commands to Bose | GPIO5 TX | T1IN pin 11 → T1OUT pin 14 | Ring |
| Responses from Bose | GPIO4 RX | R1OUT pin 12 ← R1IN pin 13 | Tip |
| Signal reference | GND | GND pin 15 | Sleeve |
| Supply | 3.3 V | VCC pin 16 | No connection |

These are the contacts on the plug at the console end. Jack footprint numbering varies. Check tip, ring and sleeve with a continuity meter. Use the charge pump capacitors recommended for the exact [transceiver and supply](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX3222-MAX3241.pdf).

The reference board's second channel uses GPIO17 TX and GPIO16 RX on J4. Move the cable and change both UART pins together if using that channel. Confirm the pins are free on your board. GPIO5 is a boot strapping pin on the original ESP32. Avoid external pull resistors that change its reset level.

## Serial settings

Use 19200 baud, 8 data bits, no parity, one stop bit and no flow control. The MAX3232 handles signal inversion. Keep the ESPHome serial logger disabled with `logger.baud_rate: 0`. Network logs still work.

## Troubleshooting

If commands work but replies are corrupt, check sleeve continuity from the ESP32 ground to the far end of the cable first. A broken ground produced partial frames on the reference installation.

For a loopback test, disconnect the cable from the Bose console. With the cable still attached to the converter, bridge tip and ring at the free plug. Enable temporary [UART debugging](https://esphome.io/components/uart/#debugging) on the existing bus, use DEBUG logging and press **Bose Sync** once. The bytes received should match the transmitted query. A Ready timeout is expected because the console is disconnected. Remove the bridge before reconnecting the console. Remove temporary logging after testing.

If loopback succeeds but the console does not respond, check that tip and ring go to the right contacts. Loopback alone cannot identify swapped contacts.
