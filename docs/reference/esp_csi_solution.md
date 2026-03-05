# ESP-CSI Reference Notes

Source: [Espressif Techpedia: Introduction to ESP-CSI Solution](https://docs.espressif.com/projects/esp-techpedia/en/latest/esp-friends/solution-introduction/esp-csi/esp-csi-solution.html) (official Espressif doc)

## Features & Capabilities
- CSI (Channel State Information) extracts phase, propagation delay, SNR, channel matrix, and spatial data beyond RSSI, enabling indoor positioning, environmental monitoring, and human perception workloads directly on the ESP32.
- The solution is software-only—no extra hardware beyond the ESP-series chips is required—so it supports real-time inference with low latency and high interference resistance because CSI reflects the channel attenuation coefficients.
- CSI provides fine-grained frequency-domain data per subcarrier, so we can reason about multiple objects in the RF field simultaneously.

## Advantages
- **No additional cost:** Uses built-in Wi-Fi features of the ESP chips.
- **Real-time:** On-device processing is feasible, ideal for fast proximity decisions.
- **Interference resistance:** CSI values remain stable as long as the channel is unchanged.
- **Fine granularity:** Subcarrier-level fidelity helps differentiate objects and motions.

## Reference Scenarios
- **Intruder detection:** Choose sensitive subcarriers and monitor non-line-of-sight paths for passive intrusion alarms.
- **Positioning/ranging:** Leverage amplitude and phase fingerprints across subcarriers for finer distance estimates.
- **Human activity recognition:** High sensitivity to motion/gestures supports smart-home and health-monitoring uses.

## Multi-Antenna Deployment Notes
- Espressif’s common-crystal multi-antenna solution (esp-crab) demonstrates both self-transmission/self-reception and single-transmission/dual-reception modes using ESP32-C5 chips for phase-synchronized sensing.
- We can mimic the concept using a transmitter board and a CSI-harvesting ESP32-S3 (or multiple listeners) so the transmitter continuously emits packets while the sensing board observes reflections.
- This layered setup supports both short-range fine-grained sensing (co-located Tx/Rx) and larger-area sensing (separated Tx and Rx boards) that we can adapt depending on our mounting location.

## Takeaways for CSI Robot
- Focus on controlled transmissions from a known source (another ESP32-S3 board) so we can correlate CSI frames with object proximity.
- Ensure we configure CSI to capture HT40/HE-LTF subcarriers (LLTF, HT-LTF, STBC) for richer data.
- Leverage on-device filtering and packet classification instead of streaming raw CSI off-board.
