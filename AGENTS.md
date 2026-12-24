# HarbourChime Build & Deploy Rules
- Target: Commodore Callback 8020 (Sailfish OS 5.3), built against `SailfishOS-5.1.0.11-aarch64`.
- Strictly Qt 5.6 APIs only (no Qt 5.8+ APIs or imports).
- UI: Silica UI showing the native Ambience wallpaper; D-pad + center-select list navigation; no hidden pulley menus; no custom bottom soft-key hints (use OS-rendered bar).
- Notifications: Transient Nemo.Notifications (`isTransient: true`, `previewSummary`).

## Build & Deploy Commands
After editing QML/C++ files, build and deploy automatically from `C:\Users\Pinapple\Dev\HarbourChime`:
- Build: `& "C:\SailfishOS\bin\sfdk.exe" --no-session build`
- Deploy to device: `& "C:\SailfishOS\bin\sfdk.exe" --no-session config device="Callback 8020 (ARM 64bit)"; & "C:\SailfishOS\bin\sfdk.exe" --no-session deploy --sdk`
- Device SSH: `ssh -i "C:\Users\Pinapple\.ssh\qtc_id" defaultuser@192.168.86.38`
