<h1 align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/images/hero.png">
    <img src="docs/images/hero.webp" width="100%" alt="DeskBud: small living companions for your desktop. Bub is petted, picked up, thrown across the screen, and runs back to the cursor while another Bud naps.">
  </picture>
</h1>

<p align="center">
  <img alt="Status: early development" src="https://img.shields.io/badge/status-early_development-ff9db4?style=flat-square">
  <img alt="Windows 10 and 11" src="https://img.shields.io/badge/Windows-10_%7C_11-7c86d0?style=flat-square">
  <img alt="Linux with X11" src="https://img.shields.io/badge/Linux-X11-7c86d0?style=flat-square">
  <img alt="C++23" src="https://img.shields.io/badge/C%2B%2B-23-6660ad?style=flat-square">
  <img alt="Qt 6.8 or newer" src="https://img.shields.io/badge/Qt-6.8%2B-6660ad?style=flat-square">
</p>

<p align="center">
  <a href="#say-hello-to-bub">Meet Bub</a> ·
  <a href="#try-it">Try it</a> ·
  <a href="#light-on-your-computer">Performance</a> ·
  <a href="#make-your-own-bud">Make your own</a> ·
  <a href="#documentation">Documentation</a>
</p>

DeskBud puts small living companions, called Buds, on your desktop. Bub, the first one, breathes, blinks, watches your cursor, wanders about, dozes off, and can be poked, petted, picked up and thrown.

Everything runs on your computer. There is no account, no telemetry and no internet connection.

> [!NOTE]
> DeskBud is in early development. The desktop companion works on Windows 10 and 11 and runs on Linux with X11. DeskBud Studio already has a character editor; the tools for drawing and animating are still to come. [ROADMAP.md](ROADMAP.md) lists what is done and what is not.

## Say hello to Bub

<table>
  <tr>
    <td align="center" valign="top" width="33%"><img src="docs/images/poke.webp" alt="Bub is clicked several times: startled, then giggling, then grumpy"><br><b>Click</b><br>Giggles, or gets startled. Too many pokes make it grumpy.</td>
    <td align="center" valign="top" width="33%"><img src="docs/images/pet.webp" alt="The cursor strokes Bub's head and hearts float up"><br><b>Stroke its head</b><br>Enjoys it, with hearts.</td>
    <td align="center" valign="top" width="33%"><img src="docs/images/drag.webp" alt="Bub is picked up and swings below the cursor"><br><b>Drag</b><br>Dangles and swings from where you grabbed it.</td>
  </tr>
  <tr>
    <td align="center" valign="top"><img src="docs/images/throw.webp" alt="Bub is thrown across the screen, bounces, and runs back"><br><b>Let go while moving</b><br>Flies, bounces and tumbles.</td>
    <td align="center" valign="top"><img src="docs/images/celebrate.webp" alt="Bub is double-clicked and jumps for joy with stars"><br><b>Double-click</b><br>Celebrates.</td>
    <td align="center" valign="top"><img src="docs/images/sleep.webp" alt="Bub yawns, falls asleep, and wakes up when clicked"><br><b>Leave it alone</b><br>Gets sleepy and naps. A click wakes it.</td>
  </tr>
</table>

**Right-click** opens Bub's menu, where you can ask for a wave or a dance, change its size, or add another Bud.

How you treat Bub changes its mood, and its mood shows:

<p align="center">
  <img src="docs/images/moods.png" width="100%" alt="Six moods of Bub: content, happy, surprised, grumpy, tired and fast asleep">
</p>

## Try it

There is no installer yet, so you build DeskBud yourself. On Windows, with the tools from [DEVELOPMENT.md](DEVELOPMENT.md) installed:

```powershell
tools\dev.ps1 run
```

For Linux, follow the steps in [DEVELOPMENT.md](DEVELOPMENT.md#linux).

Choose **Open DeskBud** in the tray menu for DeskBud Studio. The tray icon also spawns, hides and pauses Buds, starts focus mode and holds the settings. If a Bud goes missing or click-through is on, choose **Find my Buds** there or start DeskBud again.

## Light on your computer

Bub only redraws as often as it needs to, and clicks around it go straight through to whatever is underneath.

| One Bub | Measured |
| --- | --- |
| CPU, idle | 0.1 to 0.3% |
| CPU, active | about 1.2% |
| Memory | 58 to 65 MB |
| Time until visible | 0.3 s |

Measured on Windows 11 with a Ryzen 5 7500F, an RTX 4060 Ti and a 180 Hz display. [ROADMAP.md](ROADMAP.md) has the details.

## Make your own Bud

<p align="center">
  <img src="docs/images/studio.webp" width="100%" alt="The Character Editor in DeskBud Studio, with a mint green Bud wearing bunny ears and glasses and a list of its parts">
</p>

In DeskBud Studio you recolour a Bud, give it ears, horns, a hat or glasses, and set its personality and how it moves. Not sure where to start? **Surprise me** makes one up. Everything can be undone, saving updates the Buds already on your desktop, and **Save picture** exports a transparent PNG.

In the **Animation Studio** you teach it new moves: grab an arm, turn it, pick another moment and turn it again. A timeline with keys, curves, onion skin and effects is there when you want more. The **Workshop** has ready-made sets of animations, and saves your Buds and animations as files that friends can open. It all works offline.

Underneath, a character is a folder of JSON files with vector artwork, animations, physics and personality. You can also write them by hand, and Bub is built with exactly the same format. This is a complete nod, with three hearts:

```json
{
  "nod": {
    "duration": 0.6,
    "tracks": {
      "face.y": [[0, 0, "out"], [0.2, 5, "inOut"], [0.6, 0]],
      "mouth.morph.open": 0.4
    },
    "events": [[0.2, "hearts:3"]]
  }
}
```

[CHARACTER_FORMAT.md](CHARACTER_FORMAT.md) explains the rest.

## Documentation

- [CHARACTER_FORMAT.md](CHARACTER_FORMAT.md): make your own character
- [ARCHITECTURE.md](ARCHITECTURE.md): how the code is organised and why
- [DEVELOPMENT.md](DEVELOPMENT.md): build, test and debug
- [ROADMAP.md](ROADMAP.md): progress, known issues and plans
- [CHANGELOG.md](CHANGELOG.md)

<sub>The pictures on this page are Bub itself, filmed by [a small tool](tools/budsheet) that runs DeskBud's own animation and physics with a scripted cursor. The desktop behind it is drawn.</sub>
