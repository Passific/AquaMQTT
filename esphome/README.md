# AquaMITM on ESPHome

This local ESPHome component embeds the serial frame parser, protocol codecs, state proxies, and MITM tasks it needs. It does not include or reference the standalone AquaMQTT source tree and has no third-party protocol-library dependencies. Home Assistant entities are sent over ESPHome's native API.

## Setup

1. Copy `aquamitm-example.yaml` and `secrets.yaml.example` into your ESPHome configuration directory. Create `secrets.yaml` with your Wi-Fi credentials.
2. Keep the local `components` directory beside the YAML and use ESPHome's local `external_components` source as shown in the example.
3. Select the board, framework (`arduino` or `esp-idf`), and hardware preset. `nano_esp32` uses the Nano ESP32 PCB pin mapping; `esp32_devkit` selects the ESP32-S3 DevKit pin map. `hardware: custom` accepts explicit GPIO pins.
4. Use `mode: mitm` for the two-UART bridge, which is restricted to ESP32-S3. Use `mode: listener` for the single-UART observer on other ESP32 variants; custom hardware needs only `main_rx_pin` in listener mode. Override controls are only exposed in MITM mode.
5. `protocol` defaults to `auto`, which detects and includes Legacy, Next, and Odyssee. Set it to one of those versions to compile only that codec; a fixed selection will not detect or accept other protocol versions.
6. Set `stop_bits: 1` only for heat pumps that require 8N1. The default is 9550 baud, 8N2.
7. Configure the ESPHome API integration in Home Assistant.

The example uses ESPHome SNTP for the HMI time/date override. Remove `time_id` and the `time:` block to disable it. Sensor, binary sensor, text sensor, and control entities are created automatically in MITM mode; less commonly used readings and potentially disruptive controls are disabled by default and can be enabled in Home Assistant. Entity names and metadata are managed by the component. Listener mode does not create controls.

Set `baud_rate` to configure the heat-pump UART serial-link speed. The default is `9550`.

Set `debug_frame_timing: true` to compile frame-to-frame timing diagnostics or `debug_dropped_messages: true` to compile dropped-byte diagnostics. Both features emit to the ESPHome/serial log every five seconds and are omitted when not enabled.

Set `override_time_and_date: false` to prevent the component from overriding the heat pump clock and calendar. The default is `true`.

Set `max_water_temperature` and `absence_water_temperature` to configure the allowed target-temperature range. They default to `62.0` and `20.0` degrees Celsius respectively.

The protocol implementation is stored under `components/aquamitm/protocol` and can be copied or versioned independently from the standalone firmware repository.
