# DeskBud

DeskBud puts small living companions, called Buds, on your desktop. Bub, the first one, breathes, blinks, watches your cursor, wanders about, dozes off, and can be poked, petted, picked up and thrown.

Everything runs on your computer. There is no account, no telemetry and no internet connection.

**Status:** early development. The desktop companion works on Windows 10 and 11 and runs on Linux with X11. The DeskBud Studio editor is not built yet. [ROADMAP.md](ROADMAP.md) lists what is done and what is not.

## Try it

On Windows, with the tools from [DEVELOPMENT.md](DEVELOPMENT.md) installed:

```powershell
tools\dev.ps1 run
```

| Do this | Bub does this |
| --- | --- |
| Click | Giggles, or gets startled; too many pokes make it grumpy |
| Stroke its head with the cursor | Enjoys it, with hearts |
| Drag | Dangles and swings from where you grabbed it |
| Let go while moving | Flies, bounces and tumbles |
| Double-click | Celebrates |
| Right-click | Opens its menu |

The tray icon spawns, hides and pauses Buds, starts focus mode and holds the settings. If a Bud goes missing or click-through is on, choose **Find my Buds** there or start DeskBud again.

## Documentation

- [CHARACTER_FORMAT.md](CHARACTER_FORMAT.md): make your own character
- [ARCHITECTURE.md](ARCHITECTURE.md): how the code is organised and why
- [DEVELOPMENT.md](DEVELOPMENT.md): build, test and debug
- [ROADMAP.md](ROADMAP.md): progress, known issues and plans
- [CHANGELOG.md](CHANGELOG.md)
