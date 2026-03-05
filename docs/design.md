# CSI Proximity Robot — Redesign Plan & Architecture

## Objectives
1. Build a modular ESP32-S3 firmware whose *main loop* (or coordinated tasks) does the following: collect 100 CSI samples per second, normalize them into usable environmental features, translate that into object proximity estimates, and log distance values for every inference.
2. Every module must be replaceable; encapsulate CSI collection, signal conditioning, decision-making, and logging behind well-defined APIs.
3. Document the plan in Notion (see existing `Molty Home` -> Fitness/Household structure) before implementation, then implement the refactored firmware.

## Reference Foundations
- **ESP-CSI datasheet** (Espressif Techpedia): highlights capturing amplitude/phase per subcarrier, real-time sensing, and multi-antenna setups without extra hardware. → informs our choice to treat CSI as rich subcarrier data rather than mere RSSI.
- **ESP-IDF Build System Guide**: reinforces building via modular components, managing configs with `sdkconfig`, and keeping `idf.py` as the canonical workflow. → drives our component-based architecture.

## System Architecture
1. **CSI Capture Module** (`components/csi_capture/`)
   - Handles Wi-Fi configuration (LLTF/HT-LTF/STBC enabling, bandwidth, channel) using `esp_wifi_set_csi_config()` after Wi-Fi is running.
   - Registers CSI callbacks and batches samples into a 100 Hz queue (possibly using `esp_timer` or dedicated task to sample frames).
   - Exposes a thread-safe API for downstream processors (e.g., `csi_capture_consumer_get_batch()`).

2. **Signal Conditioning Module** (`components/signal_processing/`)
   - Pulls raw CSI reports from the capture queue.
   - Normalizes amplitude/phase, filters noise, computes aggregates (e.g., mean amplitude per subcarrier, differential changes over time). This is where we convert the raw CSI `rx_ctrl` + payload into stable, usable features.
   - Supports plug-in algorithms (FFT, PCA, or per-subcarrier metrics) so we can swap strategies later.

3. **Decision Module** (`components/proximity/`)
   - Consumes the conditioned feature stream and maps it to object proximity (meters/centimeters) relative to the ESP32 array.
   - Maintains a running baseline of CSI when the environment is static and computes deltas for moving objects.
   - Outputs structured decisions (distance + direction/per-subcarrier weights) into a logging queue.

4. **Logging & Telemetry Module** (`components/logging/`)
   - Takes proximity decisions and logs them via console, circular buffer, or telemetry endpoint.
   - Stores timestamps, average distance, and confidence metrics.
   - Supports ondemand requests (e.g., `esp_log` or `http` endpoint in future) without touching core CSI logic.

5. **Loop Orchestration (`main/app_main.c`)**
   - Initializes each module in order (`nvs_flash`, `wifi`, `csi_capture`, `signal_processing`, `proximity`, `logging`).
   - Spawns FreeRTOS tasks with appropriate priorities (high priority for CSI capture, lower for logging) so the pipeline remains deterministic (100 CSI samples/s target).
   - Exposes configuration hooks (menuconfig) for sampling rates, logging verbosity, and whether to enable autop-run for object detection.

## External CSI Source
- Based on the ESP-CSI multi-antenna references, we will pair the sensing ESP32-S3 with a **second ESP32-S3 board** acting as the transmitter. This keeps the CSI source deterministic and allows us to send known packets (ESP-NOW or controlled Wi-Fi frames) without depending on an external router’s traffic.
- The transmitter board will emit periodic CSI-friendly packets (configurable frequency), giving our sensor board enough frames to reach the 100 Hz target.
- Later we can explore `esp-crab` style mode-switching (self Tx/Rx vs separate Tx) to adjust sensing range.

## Implementation Steps
1. Spin up new ESP-IDF components matching the module breakdown, each with `CMakeLists.txt` and public headers.
2. Rebuild `main/app_main.c` to call the component init/loop logic rather than bare `configure_csi()` callbacks.
3. Use queues/semaphores to transfer CSI data across modules at 100 Hz; include watchdog triggers so a hung module raises alerts.
4. Document Notion page (Proximity/CSI) summarizing architecture and update `docs/design.md` accordingly.
5. Create a companion Git repository `esp32-proximity-csi` (initial commit) and push once components are ready; share repo ownership (add Antonio) when remote is available.

## Required Tools & Dependencies
- ESP-IDF v5.5 (already bootstrapped). Keep `idf.py` as the build/flashing wrapper for consistent tooling.
- Use `idf_component.yml` metadata to describe dependencies (e.g., `csi_capture` depends on `esp_wifi` and `esp_csi`).
- Maintain `sdkconfig.defaults` for default sampling rate (100 Hz) and logging levels so subsequent builds remain deterministic.

## Next Moves
- Draft the Notion entry (Molty Home -> Projects) describing the new modular pipeline and the dual-board CSI topology.
- Create the new components folder structure and implement the skeleton (empty tasks + queue definitions). Keep the earlier code to handle CSI set-ups but reorganize under the new modules.
- After verifying builds, commit to the new repo and share link.
