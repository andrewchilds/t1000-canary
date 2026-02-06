# T1000 / Canary Watch

![Finished Watch](/static/backyard.jpg)

An open-source CGM (continuous glucose monitor) watch for people with Type 1 diabetes. Displays real-time blood glucose data from Dexcom on your wrist.

Here is [a long article](https://andrewchilds.com/posts/building-a-t1d-smartwatch-from-scratch) that details how and why it was made.

## Project Overview

- **Arduino/v8** — version 8 of the firmware for a custom PCB built around the ESP32-S3, with an ST7789 display, BMA400 accelerometer, and DRV2605 haptic driver. Communicates with the iOS app over BLE.
- **iOS** — Companion iPhone app that fetches glucose data from the Dexcom Share API and relays it to the watch.
- **KiCad** - Original KiCad files from v9 of the PCB. Some files reference the [T1000-parts](https://github.com/andrewchilds/T1000-parts) repo.

## Building

### Firmware

Open `Arduino/v8/v8.ino` in the Arduino IDE. Install the ESP32 board package, then compile and upload to your board.

### iOS

Open `iOS/Canary.xcodeproj` in Xcode. You'll need to set your own development team and bundle identifier before building.

## Disclaimer

This software is not a medical device and is not intended to diagnose, treat, or manage any medical condition. Use at your own risk. Always consult a healthcare professional for medical decisions.

## License

MIT.

All third-party library licenses for the Arduino project are listed in [THIRD_PARTY_LICENSES](THIRD_PARTY_LICENSES).
