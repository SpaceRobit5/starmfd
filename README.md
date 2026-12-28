# StarMFD

![StarMFD live flight telemetry](docs/screenshot.png)

A native Linux multi-function display for **Star Citizen's official local gRPC Telemetry API** (`sc.game.telemetry.v1.GameTelemetryService`), built with C++ and Qt Quick for Omarchy.

StarMFD connects directly to Star Citizen on `127.0.0.1:2942`, follows your Omarchy theme and language live, and automatically adapts its instruments to the mode your character is in:

- **Ship Flight & Ground Vehicle** — velocity gauge, afterburner boost reserves, G-meter (live and peak), scrolling compass tape, altitude / radar altitude / VSI / atmospheric density, IFCS & landing state pills, quadrant/bubble shield visualizer, hull & fuel gauges, active quantum travel banner (destination, spool, calibration, ETA, distance), 10-channel cockpit annunciator panel, 9-bus power matrix, weapons & countermeasures, and compact pilot vitals + tracked contract.
- **Manned Turret** — turret station header, NVG indicator, fire-control modes, per-mount ready/charging status, countermeasures, host ship shields & annunciator alerts, and gunner vitals.
- **On-Foot FPS & EVA Zero-G** — radial health, oxygen, hydration, and nutrition dials, heart rate, core body temperature, intoxication status, breathable atmosphere & hazard monitor (external temperature, pressure, gravity, radiation), aUEC balance, tracked contract progress, and recent events.
- **Standby & Live Demo** — automatic reconnection with passphrase setup instructions, plus a built-in 20 Hz demo simulator covering all modes.

## Enabling Star Citizen Telemetry

1. In Star Citizen, open **Options › Comms, FOIP, VR & Head Tracking** and scroll to the bottom.
2. Turn **Game Telemetry** on (and optionally **Game Telemetry Debug Info** for client FPS, VRAM, server FPS, and ping).
3. Click **Game Telemetry Passphrase** to copy it, then press `C` in StarMFD to paste and connect.

## Shortcuts

| Key | Action |
|---|---|
| `C` | Configure telemetry endpoint and passphrase |
| `D` | Toggle live 20 Hz demo mode |
| `1` – `5` | Preview Flight, Combat/QT, Manned Turret, On-Foot FPS, or EVA Zero-G |
| `Space` | Pause or resume display updates |
| `R` | Reconnect to Star Citizen telemetry |
| `P` | Show or hide performance and network bar |
| `?` | Show or hide keyboard shortcuts |
| `Q` | Quit |

## Dependencies

On Omarchy / Arch Linux:

```bash
sudo pacman -S --needed base-devel cmake pkgconf libnghttp2 qt6-base qt6-declarative qt6-svg qt6-wayland
```

## Build, test, and install

```bash
bin/build
bin/test
cmake --install build --prefix ~/.local
```

Launch **StarMFD** from the app launcher (`Super + Space`), or run `starmfd --demo` to preview the live simulator without Star Citizen running.

To uninstall the local install:

```bash
xargs rm < build/install_manifest.txt
```

## License

MIT — see [LICENSE](LICENSE).

StarMFD is an unofficial community project built against Cloud Imperium Games' local Telemetry API and is not endorsed by or affiliated with Cloud Imperium Games or Roberts Space Industries.
