# Verification checklist

Run these checks after a clean installation or an upgrade. Start with low volume. Use an input connected to a working source.

| Check | Expected observation |
| --- | --- |
| Validate and compile | All local component files resolve. The Xiaomi dependency resolves if enabled. |
| Boot | Network logs identify Bose AV35 v3.1. No raw TX or RX dump appears with the supplied configuration. |
| Sync while powered on | Bose Ready becomes on and the active input, volume and mute state match the console. |
| Volume controls | Move the slider slightly. Check the console, then change volume on the physical remote and wait for a refresh. |
| Mute | Mute and unmute. The player follows both changes. |
| Input selection | Select two connected inputs. Verify the console and Current Source agree. |
| Standby | Power off. Confirm Off, Ready off and Current Source N/A. Check that the error count remains stable over several poll intervals. |
| Wake | Power on using the original remote after a successful sync. If the console does not send an event, use Bose Sync. |
| Diagnostics | Check the uptime after a successful query. Communication Errors should display whole numbers. |
| Optional BLE remote | Test all six mapped key codes individually. |
| Optional receiver | Confirm the Universal Media Player lists only the configured inputs. |

## If a check fails

- **Component not found** — Check that the relative path resolves to `custom_components/bose_av35/__init__.py` beside the node YAML. Clean the build files after replacing component versions.
- **Xiaomi validation error** — Keep both Xiaomi components on the same pinned revision or build without Bluetooth.
- **Incomplete frame or Ready timeout** — Check the common ground and both directions of the [serial connection](hardware.md). Compare a loopback capture with the transmitted bytes.
- **Communication error with a working cable** — Allow the console to finish starting, then press Bose Sync. Check for external commands before changing the timeout.
- **Unexpected wake from standby** — Check the time of the last power button press and the TV automation trace. A manual query can also activate the serial interface.
