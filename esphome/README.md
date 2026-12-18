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

The example uses ESPHome SNTP for the HMI time/date override. Remove `time_id` and the `time:` block to disable it. Entities are optional; add or remove keys under `aquamitm:` as needed.

The protocol implementation is stored under `components/aquamitm/protocol` and can be copied or versioned independently from the standalone firmware repository.
