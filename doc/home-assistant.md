# Home Assistant receiver

The firmware exposes a media player for power, volume and mute, a select entity for inputs, and a text sensor for the reported source. These entities work independently. To put the source selector in a single player, add the optional [Universal Media Player](https://www.home-assistant.io/integrations/universal/).

## Map your entities

Open the ESPHome device in **Settings → Devices & services**. Copy the actual entity IDs into [bose_av35_receiver.yaml](../home-assistant/bose_av35_receiver.yaml). Replace every occurrence. Home Assistant may add an area prefix or a numeric suffix.

| Example ID | Function |
| --- | --- |
| `media_player.bose_remote_bose_av35` | ESPHome player and power state |
| `select.bose_remote_bose_input` | Input commands and available options |
| `sensor.bose_remote_bose_current_source` | Source confirmed by the console |

## Install the example

Choose the method that matches your current configuration. The example is a list item beginning with `- platform: universal`.

- With no existing `media_player:` key, copy the example to `/config/bose_av35_receiver.yaml` and add `media_player: !include bose_av35_receiver.yaml` to `configuration.yaml`.
- With an existing inline list, append the example at the same indentation as the other platforms.
- With an existing list file, append the example to that file. For `!include_dir_merge_list`, place it in the included directory.

Keep only one top-level `media_player:` key. Check the configuration and restart Home Assistant. Open **Bose AV35 Receiver** and select an input while the console is on. The original ESPHome entities must stay enabled. You can leave them off the dashboard.

If the selector is missing, verify that you opened the new receiver and inspect its `source_list` attribute in Developer Tools. Compare the options with the ESPHome select entity. If the receiver does not appear, check the Home Assistant configuration log for duplicate keys, invalid IDs or an existing unique ID.

## Power automation

Use explicit `media_player.turn_on` and `media_player.turn_off` actions for desired states. A TV can reconnect in the off state after briefly reporting unavailable. Restrict the trigger to known active states so reconnects do not send repeated standby commands.
