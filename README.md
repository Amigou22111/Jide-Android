# Jide TV Control

Android application for sending TV power commands over Wake-on-LAN, TCP, and an Android IR blaster.

## Build
Requires JDK 17 and Android SDK Platform 35:
`gradle assembleDebug`

APK: `app/build/outputs/apk/debug/app-debug.apk`

## Configure
- **TV IP / hostname** and **TCP port**: for a vendor-specific TCP command endpoint.
- **TV MAC**: sends a Wake-on-LAN magic packet to UDP broadcast port 9 when Power ON is pressed.
- **Power ON/OFF TCP bytes**: hexadecimal bytes sent to the configured endpoint.
- **IR carrier**: usually 38000 Hz; use the frequency required by the remote protocol.
- **IR patterns**: alternating mark/space durations in microseconds, starting with mark. The device must have a built-in IR emitter.

The app dispatches each configured method independently. Empty command fields are skipped. Settings are saved locally on the device.
