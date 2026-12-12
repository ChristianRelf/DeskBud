# Architecture

DeskBud's runtime is a small native process that draws characters and reacts to them. DeskBud Studio, the editor, is a separate process, so closing it never affects companions and its memory is never paid for while it is closed.

```
apps/runtime      Process, windows, tray, menus, frame pacing
  platform        DesktopPlatform interface; Windows and Linux implementations
apps/studio       Pages, character editor, previews
  ui              Draws a companion in a Qt Quick scene; shared by both programs
    engine        Everything testable without a desktop
```

Dependencies only point downwards. The engine knows nothing about windows; only `platform/` contains operating system calls.

## Windows on the desktop

There is no fullscreen overlay. Each companion has its own transparent window just large enough for its body, squash and effects, and it moves with the companion. Work is proportional to the pixels a character covers, and the rest of the desktop is untouched.

On Windows a companion is two windows. The visible one ignores all input. Directly beneath it, an almost invisible window is clipped to the character's silhouette and receives the mouse. This makes hit testing exact and event driven, and neither window can take the keyboard focus. Click-through hides the second window. On X11 one window uses the shape extension; on Wayland it uses the surface input region.

All coordinates are device pixels on the virtual desktop. Qt's own scaling is switched off in this process, and each monitor's scale is applied to the companions standing on it, which keeps mixed-DPI arrangements exact.

## One frame

`RuntimeController::tick` advances every companion. `Companion::update` runs in this order:

1. `InteractionTracker` turns pointer input into pokes, drags, throws and petting.
2. `BodySimulation` steps at a fixed 120 Hz and interpolates, so behaviour does not depend on the refresh rate.
3. `Brain` chooses what to do next when the current task ends. `Mood` tracks energy, annoyance, joy and affection.
4. `AnimationMixer` blends four layers: base movement, face, action and blink.
5. `SpringBones` swing arms and feet from the body's real acceleration.

`Companion::render` then applies facing, drivers and gaze, and `RigRenderer` tessellates vector shapes into one triangle mesh with antialiased edges. `CompanionItem` hands that mesh to the Qt Quick scene graph, which draws it on the GPU in a single draw call.

## DeskBud Studio

Pages are QML and contain no logic beyond presentation. What they show and change lives in `apps/studio/backend`:

- `RuntimeLink` mirrors the runtime: its Buds, settings and resource use. Changes are sent as commands and shown once the runtime reports them, so Studio never displays a setting that did not apply.
- `CharacterCatalog` lists every installed character. Built-in ones are never overwritten; editing one creates a copy.
- `CharacterEditor` holds the open character as a set of JSON documents. Every edit is applied to a copy, loaded with the same validation as any other character, and only then becomes a step in the undo history. A document that would not load can therefore never be reached. A drag or a slider movement is one step.

- `AnimationEditor` edits the clips of the character that is open in `CharacterEditor`, through the same undo history and validation. `ClipEdits` holds the changes to keys as plain functions on JSON, and `ClipUses` decides when a clip plays: in the Interact menu, on its own, or in place of a built-in action.
- `Workshop` opens, installs and saves packages, and lists the sets of animations.

Saving writes to a staging folder and swaps it in, so an interrupted save leaves the previous version intact. The runtime then reloads the character, and Buds that use it change in place without losing their position or mood.

Previews (`BudPreview`) run a real `Companion` on a desktop the size of the preview, so what moves there is what moves on the desktop.

### Packages

A `.deskbud` or `.budanim` file is a ZIP archive of the JSON documents described in [CHARACTER_FORMAT.md](CHARACTER_FORMAT.md#sharing). They come from strangers, so `engine/assets` treats them that way:

- `ZipArchive` unpacks in memory and checks every offset, size, checksum and name. It refuses encrypted archives, more than 1024 files, files above 8 MB and anything that unpacks to more than 64 MB.
- `BudPackage` accepts only the file names a character or a set of animations can have, so there is no path to escape from and nothing to run. The contents pass the same validation as an installed character.
- Nothing is written before the person has seen a preview and agreed. Installed copies get an identity of their own unless they replace an earlier version.

### The connection

The runtime listens on a local socket that only the same user can open. Both sides exchange JSON objects, one per line, of at most 1 MiB. Studio sends `hello` with its protocol number and then `command` messages; the runtime answers with `state` whenever something changed, at most five times a second, and `problem` when a command failed. Unknown commands and invalid values are refused.

## Animation

A pose is a flat array with one number per animatable channel. A clip only stores the channels it changes, and a layer only overrides those, so waving while walking needs no special cases. Starting a clip snapshots the layer's current output and fades from it, so any animation can be interrupted at any moment without a jump. Faces are morph targets between outlines of equal point count.

Impact squash, stretch, leaning and swinging limbs come from physics and are layered on top of authored clips.

## Frame pacing

| State | Rate |
| --- | --- |
| Moving, held or in the air | Display refresh rate, or the user's limit |
| Blinking, glancing, gesturing | 60 |
| Idle | 24, adjustable (15 on battery) |
| Asleep | 12 |
| Hidden or paused | 0 |

## Desktop geometry

`DesktopSpace` describes the walkable desktop: one floor per monitor along the bottom of its work area, with neighbouring monitors open to each other wherever their edges overlap. Walking off a higher floor is a fall; a higher neighbouring floor is a wall. Positions are stored as a monitor and a fraction along its floor, so they survive resolution changes.

## Data

Settings and active companions are in SQLite (`deskbud.db`) in the user's local data directory. Settings have typed defaults and ranges; unknown or invalid stored values are ignored. Characters are plain JSON, described in [CHARACTER_FORMAT.md](CHARACTER_FORMAT.md), and are validated in full before use. Nothing uses the internet; the Qt Network module is only there for the local socket below.

Only one runtime runs per data directory. Starting DeskBud again passes a command to it through a local socket restricted to the same user. A plain second launch brings every Bud back and turns off click-through, which is the way out if a Bud ever becomes unreachable.

## Decisions

- **Scene graph on Direct3D 11.** Measured for one small window: Direct3D 11 used 57 MB and Direct3D 12 used 233 MB. A software path is available as a setting for machines without usable graphics drivers.
- **Vector shapes instead of textures.** Characters stay sharp at every size, morph smoothly and use little memory. Image-based parts are planned for Drawing Studio.
- **No general entity framework.** A companion is one object composed of focused parts. Furniture and toys will show which abstractions are really shared.
