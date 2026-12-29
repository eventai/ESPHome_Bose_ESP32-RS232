# Configuration reference

The [node configuration](../esphome/bose-remote.yaml) loads a single local hub. Keep `path: custom_components` relative to the YAML file. Put the complete `bose_av35` directory under it.

## Input selection

Without an `inputs` mapping the selector exposes the ten entries below. To change their names, order or visibility, insert the following lines under the existing `bose_av35:` key, alongside `uart_id`. Keep only the inputs you use.

```yaml
  inputs:
    hdmi1: "Streaming box"
    hdmi2: "Game console"
    tv: "TV optical"
    fm: "Radio"
```

| Key | Connection |
| --- | --- |
| hdmi1, hdmi2, hdmi3 | Rear HDMI inputs 1–3 |
| input4, input5 | Rear inputs 4 and 5 |
| tv | TV optical audio |
| front_hdmi, front_av | Front HDMI and AV |
| fm, am | Radio tuners |

Use distinct, printable labels of up to 63 UTF-8 bytes. The names Off, Other, N/A, Unknown and Unavailable are reserved. Keep at least one entry. Use **SOURCE** to open the console menu. Power has its own controls.

**Bose Current Source** reports the confirmed selection, `N/A` after a confirmed power-off and `Unknown` after a communication fault. An unlisted source appears as `Source 0xNN`. The selector can retain its previous option while the console is off. Use the text sensor to display the current source.

## Timing and state

| Setting | Default | Accepted range | Purpose |
| --- | ---: | ---: | --- |
| hold_ms | 20 | 1–2000 | Simulated key press duration |
| gap_ms | 100 | 100–5000 | Minimum delay after a completed command, plus hold time for keys |
| timeout_ms | 1500 | 350–15000 | Time allowed for Ready |
| poll_ms | 5000 | 2000–60000 | Interval between running-state refresh cycles |

The controller starts in Unknown without polling. A wake event or **Bose Sync** starts readiness checks. During startup it checks about once per second for up to 20 seconds unless a fault stops the sequence earlier. A running console is queried for source, volume and room status. Uptime is requested about every 90 seconds while running.

A 16-entry queue serializes commands. Consecutive queued volume targets collapse to the most recent level. Power Off clears pending commands. Use separate Power On and Power Off actions in automations. POWER toggles and can reverse the intended result if an automation fires twice.

In standby, periodic requests stop. A manual sync or an external command can still cause traffic. Key notifications depend on the console's echo setting. After a power loss, turn on the console and press **Bose Sync** if needed.

## Diagnostics

- **Bose Operating Mode** reports Unknown, Starting, Running, Off or Communication error.
- **Bose Ready** is on only while Running. The media player starts at off and retains the last power indication during a fault.
- **Bose Uptime** formats the console's last 32-bit millisecond reading as text, for example `45 s`, `2 min 5 s`, `3 h 8 min` or `16 d 6 h 33 min`. The raw counter wraps after about 49.7 days. The value remains unchanged in standby.
- **Bose Communication Errors** is an integer displayed as text. It resets on ESP32 restart. A partial reply followed by a timeout can count as two events.

## Xiaomi remote

| Key code | Action |
| ---: | --- |
| 0 | Power on |
| 1 | Power off |
| 2 | Source menu |
| 3 | Volume up |
| 4 | Mute toggle |
| 5 | Volume down |

### Run without Bluetooth

Remove the GitHub entry for the Xiaomi components from `external_components`. Retain the local Bose entry. Remove the top-level `esp32_ble_tracker` and `xiaomi_ylyk01yl` sections at the end of the node file. The BLE MAC secret is then unused.

## Upgrade notes

1. Back up your node configuration and secrets outside the repository. Replace the six files in `esphome/custom_components/bose_av35/` together. The old `esphome/components/bose_av35/` path is ignored by Git. Remove the old local copy only after comparing your edits.
2. Keep the existing OTA password for the first update. The public example uses separate credentials for OTA, Wi-Fi, the fallback AP and the encrypted native API. If the deployed node previously used an unencrypted API, enter the new key in Home Assistant when prompted. Existing users can keep their working network and API sections when upgrading only the component.
3. Version 3.1 accepts the previous `device_class: duration` on uptime for compatibility. The new example omits it. Remove any separate display package from earlier experiments. Both diagnostic values are now text, so numeric charts need a different data source.
4. Home Assistant may retain unavailable numeric entries after the change to text. Verify the new readings before retiring obsolete entries. Review any existing automations or cards that depend on the old IDs.
5. Validate and compile before flashing. If the API connection fails to recover after OTA, reload only the affected ESPHome device entry.
