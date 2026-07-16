# XP2GDL90 Evaluation for aicopilot HIL

Date: 2026-07-15

## Verdict

XP2GDL90 is suitable as the simulated-ownship source for aicopilot hardware-in-the-loop testing. It is a small native X-Plane plugin with deterministic UDP output, standards-based GDL90 framing, configurable rates, replay-safe scheduling, and no runtime dependency outside X-Plane.

It is not an all-traffic simulator interface. The plugin emits heartbeat and ownship reports only. Live or recorded traffic must enter aicopilot through the ADS-B path, or future work must add GDL90 Traffic Reports for X-Plane AI/multiplayer aircraft.

## Data Path

```text
X-Plane 12 datarefs
  -> XP2GDL90 ownship encoder
  -> UDP 192.168.10.219:4000
  -> aicopilot GDL90 receiver
  -> fusion / RAG / SkyEyes HIL consumers
```

## Findings

- GDL90 framing includes CRC-16-CCITT, byte stuffing, and flag delimiters.
- Heartbeat output defaults to 1 Hz and ownship output to 2 Hz.
- Ownship includes latitude, longitude, 29.92 inHg pressure altitude, ground speed, vertical rate, true track, airborne state, ICAO address, and callsign.
- X-Plane replay uses wall-clock scheduling so paused or discontinuous simulator time does not permanently stop output.
- UDP unicast and broadcast targets are supported; this fork defaults to `192.168.10.219:4000`.
- Settings can be applied live and persisted in `Output/preferences/xp2gdl90.json`.
- The core encoder and socket abstraction have automated tests. CI builds and tests Windows, macOS, and Linux before packaging.

## Known Limits

- No GDL90 Traffic Report (`0x14`) messages are generated from X-Plane AI or multiplayer aircraft.
- No Ownship Geometric Altitude (`0x0B`) message is emitted. The Ownship Report altitude correctly uses X-Plane pressure altitude.
- One UDP destination is supported at a time.
- The plugin reports simulated position integrity (`NIC=11`, `NACp=11`) for EFB compatibility; these values describe the deterministic simulator source, not certified navigation performance.
- This is simulation/HIL software and is not approved for operational flight use.

## HIL Acceptance Checks

1. X-Plane loads `com.xp2gdl90.plugin` without missing-dataref or socket errors.
2. The runtime configuration reports `192.168.10.219:4000`.
3. A receiver observes valid GDL90 heartbeat (`0x00`) and ownship (`0x0A`) frames at the configured rates.
4. Frame CRCs validate and decoded ownship values match the active X-Plane scenario within encoding resolution.
5. Output continues during replay and recovers after simulator-time discontinuities.

## Measured HIL Validation

Status: **PASS** on 2026-07-15 using X-Plane 12, the Windows CI artifact from commit `2b7800f`, and the aicopilot endpoint at `192.168.10.219`.

| Check | Measured result |
| --- | --- |
| Plugin load | X-Plane loaded and enabled `com.xp2gdl90.plugin`; the plugin reported UDP target `192.168.10.219:4000`. |
| Network delivery | The endpoint captured packets from simulator host `192.168.10.28` on UDP 4000. |
| Ten-second rate sample | 10 heartbeat frames and 20 ownship frames in 10.067 seconds: 0.99 Hz and 1.99 Hz respectively. |
| Frame integrity | 30 of 30 captured frames passed the GDL90 CRC; no invalid frames were observed. |
| Identity/configuration | Decoded ICAO `ABCDEF`, aircraft tail/callsign `N172SP`, emitter category 1, NIC 11, and NACp 11. |
| Value fidelity | A GDL90 frame and X-Plane Web API snapshot were sampled 0.43 seconds apart. Position displacement matched the aircraft's speed over that interval; pressure altitude, ground speed, vertical rate, and track matched their GDL90 quantization rules. |
| aicopilot consumption | The endpoint produced fresh ownship state, classified the flight phase, populated nearby airports/runways, and generated Class B/Class D airspace advisories from the simulated flight. |

Near-coincident fidelity sample:

| Field | X-Plane source | Decoded GDL90 | Result |
| --- | ---: | ---: | --- |
| Latitude | 47.468695 | 47.468534 | Expected 18 m movement during the 0.43 s sample offset |
| Longitude | -122.333067 | -122.333128 | Expected movement during the sample offset |
| Pressure altitude | 2595.4 ft | 2575 ft | Correct 25 ft GDL90 bin |
| Ground speed | 43.482 m/s (84.52 kt) | 84 kt | Correct integer-knot encoding |
| Vertical rate | -258.3 fpm | -256 fpm | Correct 64 fpm encoding |
| True track | 17.40 degrees | 16.88 degrees | Within one 1.40625-degree GDL90 bin plus sample offset |

The installed Windows binary is `Resources/plugins/xp2gdl90/64/win.xpl`, size 504,320 bytes, SHA-256 `D6E0C335CEE84FE9DDD9E2CEC4BE343A366D98CD1E380CCA0D69C2C8D2C5F862`.
