# Harbour Chime (`harbour-chime`)

Version 1

Hourly Chime App for Sailfish OS

## Features

- Supports the Commodore Callback 8020 with D-pad and soft-key navigation.
- Repeat intervals: 15, 30, 45, and 60 minutes.
- Alert actions: notification and vibration.

## Notes

This app may contain code written and modified by AI, such as Google Gemini and Anti-Gravity. Use this software at your own discretion and your own risk when modifying your device, such as the Commodore Callback. Enabling developer mode may interfere with the ability to use your device and warranty.

## Build & Deploy

```bash
sfdk config target=SailfishOS-5.1.0.11-aarch64
sfdk build
sfdk config device="Callback 8020 (ARM 64bit)"
sfdk deploy --sdk
```

## License

MIT License — see [LICENSE](LICENSE).
