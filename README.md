# Harbour Chime (`harbour-chime`)

A native Sailfish OS hourly chime app for the Commodore Callback 8020.

## Features

- Supports the Commodore Callback 8020 with D-pad and soft-key navigation.
- Repeat intervals: 15, 30, 45, and 60 minutes.
- Alert actions: notification and vibration.

## Build & Deploy

```bash
sfdk config target=SailfishOS-5.1.0.11-aarch64
sfdk build
sfdk config device="Callback 8020 (ARM 64bit)"
sfdk deploy --sdk
```

## License

MIT License — see [LICENSE](LICENSE).
