# XP2GDL90 - X-Plane to GDL90 Bridge

[![Build Status](https://github.com/ellisrakins/xp2gdl90/actions/workflows/build.yml/badge.svg)](https://github.com/ellisrakins/xp2gdl90/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

A native X-Plane 12 plugin that broadcasts real-time ownship and TCAS traffic data in GDL90 format via UDP. This private fork is configured for the aicopilot hardware-in-the-loop endpoint while remaining compatible with ForeFlight, Garmin Pilot, WingX, and other GDL90 consumers.

## Features

- **Real-time Position Broadcasting**: Ownship position, altitude, speed, and heading
- **AI and Live Traffic Broadcasting**: Exports up to 63 sparse TCAS targets populated by X-Plane AI, LiveTraffic, multiplayer, or another traffic provider
- **High Performance**: Native C++ plugin, minimal CPU overhead
- **Cross-Platform**: Windows, macOS (Universal), and Linux support
- **Fully Configurable**: In-sim settings UI with persistent JSON configuration
- **HIL Ready**: Defaults to the aicopilot endpoint at `192.168.10.219:4000`
- **Standards Based**: GDL90 framing/CRC/byte-stuffing per Rev A (message subset below)
- **Easy Setup**: No external dependencies, works out of the box

## Quick Start

### Installation

1. **Download** the latest release from [Releases](https://github.com/ellisrakins/xp2gdl90/releases)
2. **Extract** the ZIP file
3. **Copy** the `xp2gdl90` folder to:
   ```
   X-Plane 12/Resources/plugins/xp2gdl90/
   ```
4. **Configure** your settings in-sim: **Plugins → XP2GDL90 → Settings...**
5. **Start** X-Plane 12

### Basic Configuration

Open **Plugins → XP2GDL90 → Settings...** and set:
- Target IP / Port
- ICAO address, callsign fallback, emitter category
- Update rates and accuracy values

Settings are saved to X‑Plane’s preferences folder as `Output/preferences/xp2gdl90.json`.

### aicopilot HIL Profile

The checked-in default and installed configuration target the current aicopilot endpoint:

```json
{
  "target_ip": "192.168.10.219",
  "target_port": 4000,
  "heartbeat_rate": 1.0,
  "position_rate": 2.0,
  "traffic_enabled": true,
  "traffic_rate": 1.0,
  "traffic_max_targets": 63
}
```

This stream supplies simulated ownship state plus Traffic Report messages for X-Plane TCAS slots. With LiveTraffic controlling TCAS, its adsb.fi targets are therefore carried through the same GDL90 capture/replay path used by aicopilot and SKyEyes.

### Finding Your iPad's IP Address

**iOS (iPad/iPhone):**
1. Open **Settings** → **Wi-Fi**
2. Tap the **(i)** icon next to your connected network
3. Note the **IP Address** (e.g., 192.168.1.100)

**Android:**
1. Open **Settings** → **Network & Internet** → **Wi-Fi**
2. Tap your connected network
3. Note the **IP address**

## Compatible Applications

| Application | Port | Tested |
|------------|------|--------|
| ForeFlight | 4000 | Yes |
| Garmin Pilot | 4000 | Yes |
| WingX Pro | 4000 | Not tested |
| FltPlan Go | 4000 | Not tested |

## Building from Source

### Prerequisites

- **CMake** 3.16 or higher
- **C++17 compiler**:
  - Windows: Visual Studio 2019+ or MSVC
  - macOS: Xcode Command Line Tools
  - Linux: GCC 7+ or Clang 6+
- **X-Plane SDK** (included in `SDK/` directory)

### Build Instructions

#### Windows

```bash
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
```

#### macOS

```bash
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

#### Linux

```bash
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

The plugin will be built in `build/` directory:
- Windows: `win.xpl`
- macOS: `mac.xpl` (Universal binary)
- Linux: `lin.xpl`

## Configuration Reference

### Network Settings

```json
"target_ip": "192.168.10.219",
"target_port": 4000
```

Use a specific host, a subnet broadcast address such as `192.168.10.255`, or the global broadcast address `255.255.255.255`.

### Ownship Settings

```json
"icao_address": 11259375,
"callsign": "N12345",
"emitter_category": 1
```

`icao_address` is stored as a 24-bit decimal value. The in-sim UI accepts hexadecimal. The aircraft tail number overrides the fallback callsign when available. Common emitter categories are 0 (unknown), 1 (light), 2 (small), 3 (large), 5 (heavy), 7 (rotorcraft), and 9 (glider).

### Update Rates

```json
"heartbeat_rate": 1.0,
"position_rate": 2.0
```

### Accuracy Settings

```json
"nic": 11,
"nacp": 11
```

The high-integrity defaults prevent EFB applications from filtering the simulated ownship report.

### Traffic Settings

```json
"traffic_enabled": true,
"traffic_rate": 1.0,
"traffic_max_targets": 63
```

Traffic slots start at index 1; slot 0 is X-Plane ownship. Slots are scanned sparsely because X-Plane does not guarantee consecutive TCAS entries. TCAS geometric altitude is converted to pressure altitude by applying the current ownship pressure/geometric offset, and weight-on-wheels supplies the air/ground state when available. Targets with a reported Mode-S code retain it as an ADS-B ICAO address. Built-in AI targets without one receive a deterministic synthetic address and the GDL90 `TIS-B Track File` address type, so they remain visible without impersonating a real ICAO allocation. Traffic reports use conservative NIC/NACp 8 values and unknown emitter category rather than claiming simulator-ownship integrity.

## Troubleshooting

### Plugin doesn't load

1. Check `X-Plane 12/Log.txt` for error messages (look for `[XP2GDL90]` entries)
2. Ensure plugin is in correct folder: `Resources/plugins/xp2gdl90/`
3. Verify plugin structure:
   ```
   xp2gdl90/
   ├── mac.xpl (macOS)
   └── xp2gdl90.json (created after first Save)
   ```
   Or for Windows/Linux:
   ```
   xp2gdl90/
   ├── 64/
   │   ├── win.xpl (Windows)
   │   └── lin.xpl (Linux)
   └── xp2gdl90.json (created after first Save)
   ```

### Aircraft not showing up in EFB

**Important:** Many EFB applications (especially ForeFlight and Garmin Pilot) **filter out low-accuracy GPS reports**. The default configuration uses `nic=11` and `nacp=11` (highest accuracy) to ensure compatibility with all EFB apps.

**Checklist:**
1. Verify `NIC = 11` and `NACp = 11` in **Plugins → XP2GDL90 → Settings...**
2. Confirm plugin is enabled (check Plugins menu → XP2GDL90)
3. Ensure GPS is available in X-Plane (not in a hangar, GPS panel powered on)
4. Check X-Plane's `Log.txt` for `[XP2GDL90] Plugin enabled` message

### EFB app not receiving data

1. **Network connection**: Ensure X-Plane computer and EFB device are on the **same Wi-Fi network**
2. **IP address**: Confirm `target_ip` in config matches your EFB device's IP
   - Don't use `127.0.0.1` or `localhost` if EFB is on a different device
3. **Firewall**: Ensure **UDP port 4000 is allowed** on both devices
4. **Try broadcast mode**: Set `target_ip = 255.255.255.255` to broadcast to all devices
5. **Restart**: Restart both X-Plane and the EFB app

### Performance issues

If you experience frame rate drops, lower the update rates:

```json
"position_rate": 1.0,
"heartbeat_rate": 0.5
```

### Advanced Debugging

If you need to troubleshoot at a deeper level, you can enable debug logging:

```json
"debug_logging": true,
"log_messages": true
```

Then check `X-Plane 12/Log.txt` for detailed output.

## GDL90 Protocol Details

This plugin currently transmits a subset of GDL90 messages:

| Message ID | Name | Description |
|------------|------|-------------|
| 0x00 | Heartbeat | Status and timing information (1 Hz) |
| 0x0A | Ownship Report | Own aircraft position and status |
| 0x14 | Traffic Report | X-Plane TCAS targets from LiveTraffic/AI/multiplayer |

Other GDL90 message types (e.g., Uplink Data and Ownship Geometric Altitude) are not transmitted yet.

### Message Format

All transmitted messages follow the GDL90 framing rules:
- CRC-16-CCITT error checking
- Byte stuffing for 0x7D and 0x7E characters
- Flag bytes (0x7E) for message framing

## Technical Details

### Architecture

```
X-Plane DataRefs
       ↓
GDL90 Encoder (C++)
       ↓
UDP Broadcaster
       ↓
Network (UDP)
       ↓
EFB Application
```

### Performance

- **CPU Usage**: < 0.1% on modern systems
- **Memory**: ~1 MB
- **Network Bandwidth**: ~2-5 KB/s

### X-Plane DataRefs Used

| DataRef | Purpose |
|---------|---------|
| `sim/flightmodel/position/latitude` | Ownship latitude |
| `sim/flightmodel/position/longitude` | Ownship longitude |
| `sim/flightmodel2/position/pressure_altitude` | Ownship pressure altitude (29.92 inHg) |
| `sim/flightmodel/position/groundspeed` | Ownship ground speed |
| `sim/flightmodel/position/true_psi` | Ownship true track angle |
| `sim/flightmodel/position/vh_ind_fpm` | Vertical speed (fpm) |
| `sim/flightmodel/failures/onground_any` | Airborne status |
| `sim/aircraft/view/acf_tailnum` | Aircraft tail number (callsign) |
| `sim/cockpit2/tcas/targets/*` | LiveTraffic/AI TCAS target identity, position, velocity, and track |

## Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

### Development Setup

1. Clone the repository with submodules:
   ```bash
   git clone --recursive https://github.com/ellisrakins/xp2gdl90.git
   ```

2. Build using instructions above

3. Test in X-Plane 12

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- [X-Plane SDK](https://developer.x-plane.com/sdk/) - Laminar Research
- [GDL90 Specification](https://www.faa.gov/) - Garmin/FAA
- Inspired by the original Python implementation

## Support

- **Issues**: [GitHub Issues](https://github.com/ellisrakins/xp2gdl90/issues)
- **Documentation**: [Repository README](https://github.com/ellisrakins/xp2gdl90#readme)

## Roadmap

- [ ] Geometric altitude support (XPLM 4.1 feature)
- [x] GUI configuration panel
- [x] Traffic Report support (LiveTraffic/AI/multiplayer TCAS targets)
- [ ] FIS-B weather data integration
- [ ] Multiple simultaneous unicast targets

---

**Made with love for the flight simulation community**
