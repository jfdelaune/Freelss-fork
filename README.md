# FreeLSS

FreeLSS is a laser scanning program for the Raspberry Pi. It allows a Raspberry Pi to function as the core of a complete turntable laser scanning system.

**Version 2.0** brings FreeLSS to current Raspberry Pi OS releases (Bookworm and Trixie, 32 or 64 bit) and replaces the web interface with a modern, responsive one.

| | FreeLSS 1.x | FreeLSS 2.0 |
|---|---|---|
| Camera stack | MMAL / legacy camera (removed from Raspberry Pi OS) | **libcamera** |
| Cameras | v1 (OV5647), v2 (IMX219) | v1, v2, **Camera Module 3, HQ, Global Shutter, AI Camera**, third-party libcamera sensors |
| GPIO | wiringPi (deprecated) | Linux GPIO character device — no library, works on the **Pi 5** |
| Pin numbering | wiringPi | **BCM / GPIO** (old settings are converted automatically) |
| Wi-Fi | wpa_supplicant + ifup | **NetworkManager** (`nmcli`) |
| Service | SysV init script | **systemd** |
| Web UI | Server-generated pages, jQuery, three.js r6x | Single-page app, JSON API, three.js r187, FR/EN, dark mode, mobile |

## Supported hardware

* Raspberry Pi 3, 4, 5, Zero 2 W (Pi 4 or 5 recommended)
* Any official Raspberry Pi camera module (check it with `rpicam-hello --list-cameras`)
* Two line lasers switched by GPIO (relay / MOSFET), A4988 or DRV8825 stepper driver, optional PWM light

### Default wiring (BCM numbers)

| Function | GPIO | Physical pin |
|---|---|---|
| Right laser | GPIO24 | 18 |
| Left laser | GPIO23 | 16 |
| Motor enable | GPIO17 | 11 |
| Motor step | GPIO4 | 7 |
| Motor direction | GPIO18 | 12 |
| Lighting (PWM) | GPIO22 | 15 |

These are the same physical pins as the FreeLSS 1.x defaults, so an existing scanner does not need to be rewired.

## Install

Start from a fresh **Raspberry Pi OS Lite** (Bookworm or Trixie) installed with Raspberry Pi Imager, then:

```
sudo apt update && sudo apt full-upgrade -y
sudo apt install -y git build-essential pkg-config python3 \
    libcamera-dev libmicrohttpd-dev libjpeg-dev libpng-dev libeigen3-dev libssl-dev

git clone https://github.com/hairu/freelss
cd freelss
make
sudo make startup
```

`make startup` installs `/usr/local/bin/freelss` and the `freelss` systemd service and starts it. Open `http://<hostname>.local/` (for example `http://raspberrypi.local/`) in a browser.

Useful commands:

```
sudo systemctl status freelss     # state of the service
journalctl -u freelss -f          # logs
sudo systemctl restart freelss    # restart after changing the hardware setup
sudo make uninstall               # remove the service and binary
```

To run it by hand instead of as a service: `sudo ./src/freelss` (options: `-p PORT`, `-d` to run in the background).

The camera must not be used by another program (`rpicam-*`, `motion`, ...) while FreeLSS runs.

## Upgrading from FreeLSS 1.x

* Settings, presets and scans in `/var/lib/freelss` are kept.
* Pin numbers are converted from wiringPi to BCM on the first start, and the settings file is rewritten.
* Camera modes are mapped to the new generic modes (full resolution, half resolution, 1280 px, 640 px). Open the **Presets** page and check the camera mode.
* Run **Auto-calibrate** again, especially if you changed camera module.
* The HQ, Global Shutter and third-party lenses have no known focal length: set it in *Hardware → Camera → Override focal length*.
* Removed features: online update (the update server no longer exists), USB-stick network configuration (Windows HTA), GPU memory and camera LED settings (not used by libcamera), still-image burst mode.

## Calibration tips

* Set **Hardware → Unit of length** to millimeters *before* typing the distances (the default unit is inches).
* Use **Hardware → Image orientation** if the camera is mounted upside down.
* Enter the measured camera height (Y), distance from the turntable axis to the lens (Z) and laser offsets (X).
* Do not run *Auto-calibrate* when both laser lines already overlap on the center line (debug image 5): the
  turntable center is then undefined and it computes wrong distances that overwrite the measured ones.
* Run *Correct laser alignment* in full resolution, then check with an object of known size (a mug).
  Too small: Z is underestimated or the laser X values are overestimated.

## Development

The web interface lives in `web/` and is embedded in the executable at build time by `tools/embed_assets.py`. There is no JavaScript build step: edit the files and run `make`.

To work on a PC without a Raspberry Pi:

```
make mock                          # no libcamera / GPIO needed
FREELSS_WWW=$PWD/web sudo ./src/freelss -p 8080   # serve web/ directly, no rebuild for UI changes
```

`web/vendor/three-bundle.min.js` is a minified subset of three.js. To regenerate it:

```
npm install three esbuild
npx esbuild tools/vendor/three-entry.js --bundle --minify --format=esm --outfile=web/vendor/three-bundle.min.js
```

### HTTP API

All calls return JSON (`{"ok": true|false, "message": ...}`). POST bodies are `application/x-www-form-urlencoded`, with the same field names as the forms.

| Method | Path | |
|---|---|---|
| GET | `/api/status` | Scan progress, hardware state, free space |
| GET | `/api/scans` | Previous scans and their files |
| POST | `/api/scan/start` `degrees` · `/api/scan/stop` · `/api/scans/delete` `id` | |
| GET/POST | `/api/presets` · `/api/presets/save` · `/api/presets/activate` `id` · `/api/presets/delete` | |
| GET/POST | `/api/setup` · `/api/setup/save` · `/api/setup/restore` | |
| POST | `/api/laser` `side=left|right` · `/api/lasers/off` · `/api/table/rotate` `degrees` · `/api/table/disable` | |
| POST | `/api/calibrate/auto` · `/api/calibrate/lasers` · `/api/debug` · `/api/exposure` · `/api/light` `intensity` | |
| GET/POST | `/api/network` · `/api/network/scan` · `/api/network/connect` | |
| GET/POST | `/api/mounts` · `/api/mounts/mount` · `/api/mounts/unmount` · `/api/photos` | |
| POST | `/api/security/save` · `/api/system/reboot` · `/api/system/shutdown` | |
| GET | `/api/logs` | Last 300 log lines |
| GET | `/camImage`, `/camImageL` (with calibration lines), `/renderImage?id=&ROTATION=&PIXEL_RADIUS=&WIDTH=`, `/livePly`, `/dl/<id>.<ext>`, `/dbg/<n>.png` | Binary data |

## License

GPL v3 — see `LICENSE`. Third-party licenses: `web/licenses.txt` (also served at `/licenses.txt`).
