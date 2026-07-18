# aicopilot HIL profile

This fork integrates upstream `xp2gdl90` v2 traffic, ForeFlight, protocol,
settings, and MSFS work with the behaviors required by the aicopilot
X-Plane/SkyEyes validation loop.

## Installation

1. Build the `xp2gdl90` target in Release mode.
2. Stop X-Plane before replacing `Resources/plugins/xp2gdl90/64/win.xpl`.
3. Copy `config/aicopilot-hil.json` to
   `X-Plane 12/Output/preferences/xp2gdl90.json`.
4. Start the Jetson with the `hil_xplane` scenario before starting a flight.

The profile intentionally sets `foreflight_auto_discovery` to `false`.
Discovery is useful for direct EFB use, but in HIL it can redirect the stream
away from the source-locked Jetson destination `192.168.10.219:4000`.

## Retained aicopilot behavior

- Replay-safe broadcast timing uses monotonic elapsed time while replay is
  active and resets all scheduled streams on clock-domain changes.
- AI targets without Mode-S addresses receive deterministic synthetic track
  identities instead of disappearing from a mixed TCAS population.
- X-Plane's `-FLT_MAX` markers for unused TCAS slots are rejected so empty
  slots cannot become phantom traffic.
- Traffic altitude is pressure-corrected using the ownship difference between
  geometric and pressure altitude.
- Traffic enable, sweep rate, and maximum target count remain configurable.
- LLVM-MinGW builds avoid the MSVC-only module-definition linker flag, link
  Winsock into tests, and use a static toolchain runtime.

## Acceptance

At minimum, verify:

- GDL90 heartbeat `0x00`, ownship `0x0A`, geometric altitude `0x0B`, traffic
  `0x14`, ForeFlight ID `0x65/0x00`, and AHRS `0x65/0x01` at the Jetson.
- The Jetson fanout locks to the X-Plane workstation source address.
- LiveTraffic traffic with real Mode-S identity and built-in AI without a
  Mode-S identity both appear as stable targets.
- Rewinding X-Plane replay does not pause heartbeat, ownship, AHRS, or traffic.
- A non-standard altimeter setting does not introduce an ownship/traffic
  relative-altitude offset.

The current integration unit suite contains 113 tests. The production HIL
acceptance evidence belongs in the aicopilot repository/session artifacts,
not in generated files committed to this source tree.
