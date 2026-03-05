# Firmware skeleton for ESP32 CSI robot

This directory contains the ESP-IDF project that runs on the ESP32-S3 and performs the CSI ingestion and early control heuristics.

## Highlights

- `main/app_main.c` now drives a dedicated FreeRTOS task that dequeues CSI observations, builds a live amplitude baseline, and runs the control loop so the RX callback stays lightweight.
- CSI heuristics (baseline frames, alert thresholds, control cooldown, logging rate) are tunable via `idf.py menuconfig` thanks to the new `main/Kconfig` options.
- Frame logging can be enabled (`CONFIG_CSI_ENABLE_FRAME_LOGGING`) to emit JSON records that host scripts can capture and push into `projects/esp32-csi-robot/logs/` for offline replay.
- A standalone `components/csi_logic` module exposes the same heuristics in pure C so host tests can validate the commands without ESP hardware.

## Logging

When `CONFIG_CSI_ENABLE_FRAME_LOGGING=y`, the firmware prints lightweight JSON summaries of each CSI frame at up to `CONFIG_CSI_LOG_RATE_HZ`. Capture those with the monitor (for example `idf.py monitor | tee -a ../logs/csi_events.json`) so you have a file to feed into the offline replay tooling discussed in `projects/esp32-csi-robot/logs/README.md`.

## Offline testing

`tests/run_csi_logic_tests.sh` compiles the new `csi_logic` component alongside a host-side harness that simulates CSI frames from multiple antennas. The harness runs seven scenarios (baseline calibration, STOP/HOLD, obstacle avoidance, MOVE_FORWARD, and logging rate limiting) and asserts outcomes in simple PASS/FAIL statements. Run it any time to verify logic changes before flashing hardware.

## Next steps

1. Expand the host-side replay tooling so it can turn the monitored JSON stream into CSV/JSON datasets for rapid tuning. 
2. Add richer signal-processing heuristics (e.g., weighted phase/antenna models) inside `csi_processing_task()` while keeping the ISR path minimal.
3. Start wiring the learned proximity cues into a simple motor-control shim once the chassis exists.
