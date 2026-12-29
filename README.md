# Bose AV35 for ESPHome

Control a Bose AV35 console from Home Assistant over a wired RS-232 connection. An ESP32 sends commands through a MAX3232 and reads the console's replies. The firmware also supports a Xiaomi YLYK01YL Bluetooth remote.

**Version 3.1** · ESP32-WROOM-32 · Arduino framework · 19200 baud, 8N1

The reference hardware uses GPIO5 for TX and GPIO4 for RX. Development used ESPHome 2026.12.2. The release configuration needs a local build and a hardware check before deployment.

## What you can control

- Power, volume, mute and source selection. A separate set of buttons handles the console menus.
- The ESPHome media player and input selector can share one Home Assistant control through the [optional Universal Media Player](doc/home-assistant.md).
- While the console is running, the controller reads the current source, volume and mute state. Periodic queries stop in standby.
- Diagnostics show operating mode, readiness, console uptime and communication errors.

## Installation

1. [Connect the ESP32 and MAX3232](doc/hardware.md). Check ground continuity before powering the board.
2. Copy the contents of [esphome](esphome/) into the ESPHome configuration directory. In Home Assistant Device Builder this is usually `/config/esphome/`. Keep the following files together.

```text
esphome/
  bose-remote.yaml
  secrets.yaml
  custom_components/
    bose_av35/
      __init__.py
      bose_av35.cpp
      bose_av35.h
      button.py
      media_player.py
      select.py
```

3. Copy the keys from [secrets.example.yaml](esphome/secrets.example.yaml) into your local `secrets.yaml`. Merge them if you already have this file. Keep credentials out of Git. Generate a new [ESPHome API encryption key](https://esphome.io/components/api/#configuration-variables) for a new node. You can also generate one locally with Python.

```sh
python -c "import base64, secrets; print(base64.b64encode(secrets.token_bytes(32)).decode())"
```

4. If you have the Xiaomi remote, enter its Bluetooth MAC address. Otherwise follow [Run without Bluetooth](doc/configuration.md#run-without-bluetooth) before validating.
5. In ESPHome Device Builder, choose **Validate**, then **Install**. Use USB for a blank ESP32. For an existing installation, read [Upgrade notes](doc/configuration.md#upgrade-notes) first.
6. Add the node to Home Assistant through **Settings → Devices & services → ESPHome**. Enter the same API key when prompted. Switch the console on, wait for the green LED and press **Bose Sync** once. Check that **Bose Ready** is on and the reported source matches the console.

### Command line

From the repository root, with the [ESPHome CLI](https://esphome.io/guides/getting_started_command_line/) installed and secrets configured, run the following commands. Only the last command flashes the device.

```sh
esphome config esphome/bose-remote.yaml
esphome compile esphome/bose-remote.yaml
esphome run esphome/bose-remote.yaml
```

## Documentation

| Guide | Contents |
| --- | --- |
| [Hardware](doc/hardware.md) | Jack contacts, MAX3232 wiring and loopback test |
| [Configuration](doc/configuration.md) | Input names, timing, BLE buttons, diagnostics and migration |
| [Home Assistant](doc/home-assistant.md) | Unified receiver, entity mapping and safe power actions |
| [Verification](doc/verification.md) | Tests for serial communication, controls and standby |

## Support the project

If this project is useful to you, consider supporting its ongoing development and maintenance.

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/tonycastek)

Thank you for your support!

## Project and dependencies

The local component lives in [esphome/custom_components/bose_av35](esphome/custom_components/bose_av35/). The example loads the Xiaomi components from [syssi/esphome-yeelight-ceiling-light](https://github.com/syssi/esphome-yeelight-ceiling-light/tree/f8b538004c1d9e6815b433e09caaa5074f88df47) at a pinned revision. The first BLE build requires access to that repository.

The serial implementation follows the *Installer's Guide to the Bose Serial Interface*, June 28, 2011, especially sections 3–7. This is an independent community project. Bose and Xiaomi are trademarks of their respective owners.

See [LICENSE](LICENSE) for the GNU General Public License, version 3. Third-party components and documentation retain their own terms.
