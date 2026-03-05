# Plan: ESP32-S3 CSI Robot (Software Phase)

## Goals for initial sprint
1. Document the CSI data flow and clearly define how CSI amplitude and phase map to obstacle proximity.
2. Establish the tooling and repository layout needed to experiment with the CSI driver (build scripts, data capture logs, sample code wrappers).
3. Prototype the first sensing loop that reads CSI frames, applies basic normalization, and logs prominent amplitude/phase features for later pattern recognition.

## Tasks
- [x] Mirror the official ESP-IDF CSI documentation locally and summarize the `esp_csi` API usage, buffer layout, and callback flows (see `docs/esp-idf-docs` and `docs/esp_csi_notes.md`).
- [x] Record the upstream ESP-CSI README plus the signal-processing primers for easy reference (done in `docs/esp-csi-README.md`, `esp-csi/docs/en/`, and `docs/esp_csi_notes.md`).
- [x] Record hardware assumptions (antenna config, expected signal paths) in `docs/hardware.md` for future calibration discussions (initial skeleton + open questions captured).
- [x] Create an ESP-IDF project skeleton with `firmware/main/` and supporting CMake files so we can drop into `idf.py` once the toolchain is ready.
- [x] Design the signal-processing pipeline; draft stored in `docs/pipeline.md`.
- [x] Outline the control loop heuristics that will convert proximity metrics into commands (stop, turn left/right, hold) even before motors exist (see `docs/control_loop.md` and embedded firmware logic).
- [x] Set up a logging format for captured CSI frames so we can analyze them offline (CSV/JSON) and start collecting example data (`docs/logging_format.md`).
- [x] Sketch the offline replay/tuning story (see `docs/offline_replay.md`).

## Deliverables for this session
1. Project-level documentation (README, references, plan) — complete.
2. TODO list of next engineering steps with responsible details (this file). Additional scripts/configs will be added once the environment is prepared.
3. A follow-up message summarizing our progress and asking if there is a priority area (e.g., documentation capture vs firmware setup) to tackle next.
