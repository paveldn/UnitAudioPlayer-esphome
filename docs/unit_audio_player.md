# Unit Audio Player (M5Stack Unit Audio Player / N9301)

This component adds support for the **M5Stack Unit Audio Player** (N9301/N930x family) over UART.

It is designed to be used like **DFPlayer Mini-style** automations (actions/trigger/conditions) while the component itself internally handles periodic polling without requiring an `interval:` block.

## Supported hardware

- M5Stack Unit Audio Player (N9301) using the vendor UART protocol (9600 8N1)

## UART wiring

- Connect MCU TX -> Unit RX
- Connect MCU RX -> Unit TX
- Ensure a common ground

UART settings:

- Baud rate: **9600**

## Configuration

Minimal configuration:

```yaml
external_components:
  - source:
      type: local
      path: components

uart:
  id: player_uart
  tx_pin: GPIO2
  rx_pin: GPIO1
  baud_rate: 9600

unit_audio_player:
  id: audio_player
  uart_id: player_uart
```

### Options

- `assume_finished_timeout` (**Optional**, time, default: `0ms`)
  - If non-zero, the component will **assume playback finished** when polling observes the device transition to STOPPED and it remains stopped long enough.
  - The N9301 protocol does not provide a reliable asynchronous "track finished" event, so this is a polling-based heuristic.

- `polling` (**Optional**): internal query scheduler settings
  - `enabled` (**Optional**, boolean, default: `true`)
  - `interval` (**Optional**, time, default: `5s`)
    - Time between poll ticks. Each tick enqueues **at most one** query (round-robin).
  - `min_command_interval` (**Optional**, time, default: `500ms`)
    - Minimum spacing between *any* transmitted frames, applies to **all outgoing commands** (user actions + polling).
  - `boot_delay` (**Optional**, time, default: `3s`)
    - Suppress transmissions during the first `boot_delay` after boot.
  - `queries` (**Optional**, list of strings)
    - Default: `[play_status, current_track, volume, loop_mode]`
    - Allowed entries:
      - `play_status`
      - `current_track`
      - `total_tracks`
      - `volume`
      - `loop_mode`
      - `online_devices`

Example with explicit polling configuration:

```yaml
unit_audio_player:
  id: audio_player
  uart_id: player_uart
  assume_finished_timeout: 2s
  polling:
    enabled: true
    interval: 2s
    min_command_interval: 500ms
    boot_delay: 3s
    queries:
      - play_status
      - current_track
      - total_tracks
      - volume
      - loop_mode
```

## Automations

### Trigger

- `on_finished_playback:`
  - Fired when the component heuristically detects a finished playback event.

```yaml
unit_audio_player:
  id: audio_player
  uart_id: player_uart
  assume_finished_timeout: 2s
  on_finished_playback:
    - logger.log:
        format: "UAP: finished playback"
        level: INFO
```

### Actions

- `unit_audio_player.play`
- `unit_audio_player.pause`
- `unit_audio_player.stop`
- `unit_audio_player.next`
- `unit_audio_player.previous`
- `unit_audio_player.play_track:` (parameter: `track`)
- `unit_audio_player.set_volume:` (parameter: `volume` 0..30)
- `unit_audio_player.volume_up`
- `unit_audio_player.volume_down`
- `unit_audio_player.set_loop_mode:` (parameter: `mode`)
  - `ALL_LOOP`, `SINGLE_LOOP`, `FOLDER_LOOP`, `SHUFFLE`, `SINGLE_STOP`, `SEQUENTIAL_STOP`

Example button actions:

```yaml
button:
  - platform: template
    name: "Play track 1"
    on_press:
      - unit_audio_player.play_track:
          id: audio_player
          track: 1

  - platform: template
    name: "Volume 15"
    on_press:
      - unit_audio_player.set_volume:
          id: audio_player
          volume: 15

  - platform: template
    name: "Loop all"
    on_press:
      - unit_audio_player.set_loop_mode:
          id: audio_player
          mode: ALL_LOOP
```

### Condition

- `unit_audio_player.is_playing`

```yaml
on_...:
  then:
    - if:
        condition:
          unit_audio_player.is_playing: audio_player
        then:
          - logger.log: "Currently playing"
```

## Notes / limitations

- The N9301 protocol is request/response oriented; reliable async "track finished" is not available. Use `assume_finished_timeout` for heuristic triggers.
- Avoid manually polling in YAML using `interval:` unless you disable internal polling (`polling.enabled: false`).
