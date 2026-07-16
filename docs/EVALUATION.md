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
