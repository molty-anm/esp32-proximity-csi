# ESP-IDF Build System Reference

Source: [ESP-IDF Programming Guide v5.5.3 — Build System](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/build-system.html)

## Key Principles
- An ESP-IDF **project** is a tree of components plus config files; the build system collects modules from `main/`, `components/`, `bootloader_components/`, and `ESP-IDF` itself.
- Each project has a single `sdkconfig` file that defines `menuconfig` customizations; `idf.py menuconfig` edits that global config.
- The **app** (your firmware) and the **bootloader** are both built from the same project sources.
- Components compile into static libraries (`libcomponent.a`); they can be standard ESP-IDF components or third-party/custom ones managed via `components/` or `managed_components/` plus `idf_component.yml` metadata.
- The ESP-IDF tree itself is decoupled from projects via `IDF_PATH`; toolchains must already be installed and visible in `$PATH`.

## Workflow Tips & Best Practices
- Use `idf.py` as the canonical frontend; it orchestrates CMake, Ninja, and esptool for builds, flashing, and partition management.
- After the initial `idf.py build` (which runs `cmake` + `ninja`), subsequent builds only require `ninja`, but `idf.py` keeps things consistent and prints the invoked commands for traceability.
- For `flash` workflows, `idf.py flash` is convenient, but you can call `ninja flash` or `make app-flash` directly if needed (`ESPPORT`/`ESPBAUD` environment variables specify serial port/baud; `make` uses `ESPPORT=...` after the command line).
- IDEs with CMake integration can consume the same `CMakeLists.txt` files, but for special commands (flash, monitor) it's recommended to call `idf.py` so that the environment is configured correctly.

## Structural Advice
- Organize code into **modular components** (e.g., `components/wifi`, `components/csi_processing`, `components/decision`) with their own `CMakeLists.txt` and `Kconfig` when configuration is needed. This keeps modules replaceable.
- Example layout: `main/` (entrypoint), `components/<module>/` (source, include, `idf_component.yml`), `bootloader_components/`, `managed_components/`, plus `sdkconfig`, `CMakeLists.txt`, `build/` dirs.
- When needing custom data (e.g., managed external libraries), use `managed_components/<namespace>/` with `idf_component.yml` describing build metadata.
- Override Python interpreter via `-D PYTHON=python3` or use shell aliases/virtualenvs; keep Python 3.9+ consistent.

## CMake Interaction Notes
- `idf.py build` runs `cmake .. -G Ninja` then `ninja`; you can replicate manually if necessary.
- Running `ninja` automatically reruns `cmake` when sources change.
- CMake menuconfig (`idf.py menuconfig` or `ninja menuconfig`) edits the `sdkconfig` cache directly.
- Pure CMake components can be written if you prefer classical CMake style (see "writing pure CMake components").
