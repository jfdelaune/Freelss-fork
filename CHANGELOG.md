# Changelog

## 2.0 (December 2026)

* Raspberry Pi OS Bookworm / Trixie, 32 and 64 bit, Raspberry Pi 3 / 4 / 5
* libcamera camera (MMAL removed): camera v1, v2, v3, HQ, Global Shutter, AI Camera; C++20 build (libcamera 0.2 to 0.8)
* Image orientation setting (rotate 180, mirrors)
* GPIO through the Linux character device (wiringPi removed), BCM numbering with automatic migration
* Wi-Fi through NetworkManager, systemd service, clean shutdown
* New web interface: JSON API, three.js viewer, French / English, dark mode, mobile layout
* Calibration and debug images run in the background (no browser timeout), downscaled live preview
* Laser delays and calibration limits derived from the actual camera resolution
* Removed: online updates, USB HTA network setup, GPU memory / camera LED settings, burst mode
