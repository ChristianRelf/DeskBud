# Roadmap and checklist

Keep this file current: it is the record of what works. "Done" means implemented and checked, by an automated test or on a real desktop.

## Phase 1: foundation and desktop runtime (complete on Windows)

- [x] Project structure, build presets, one-command build script
- [x] Platform interface with Windows and Linux X11 backends
- [x] Transparent, frameless, non-activating companion windows
- [x] Shaped input regions; everything around the character passes through
- [x] Click-through with three ways back: tray, Find my Buds, starting DeskBud again
- [x] Always on top; hiding for fullscreen applications on any monitor (Windows)
- [x] Multiple monitors of different size, scale and refresh rate; monitor removal
- [x] Character format, loader with full validation, Bub
- [x] Animation layers, interruptible transitions, easing, events, morphs, spring limbs
- [x] Breathing, blinking, cursor tracking, walking, running, sitting, sleeping
- [x] Dragging, throwing, falling, landing
- [x] Tray menu, companion menu, settings, saved state
- [x] Automated tests for animation, physics, behaviour, assets, input, storage and single instance
- [x] Software rendering option

### Measured on Windows 11, Ryzen 5 7500F, RTX 4060 Ti, 180 Hz display, one Bub

| | Target | Measured |
| --- | --- | --- |
| Idle CPU | under 0.5% | 0.1 to 0.3% |
| Active CPU | under 3% | about 1.2% at 180 updates per second |
| Memory | under 100 MB | 58 to 65 MB |
| Time until visible | under 2 s | 0.3 s |

Ten Buds at once, all active: 2.3 to 3.2% CPU and 245 MB.

### Known issues and limits

- Windows: monitor removal and mixed scaling are covered by tests with simulated monitors, not yet by unplugging a real one.
- Linux: tested on a virtual X11 display without a compositor. Not yet tested on a real desktop, and the tray icon needs `qt6-svg-plugins`. Studio compiles there but has not been used.
- Linux: no hiding for fullscreen applications yet.
- Wayland: companions run through XWayland. Without it the compositor places windows, so Buds cannot move. Never tested.
- Each Bud has its own window and swap chain, roughly 20 MB each.
- The companion menu leaves out Change outfit until outfits exist.

## Phase 2: living companions (next)

Partly in place already: petting, moods, personality, autonomous behaviour, several Buds at once.

- [ ] Remaining default animations: climbing, sliding, hiding, playing, confused, embarrassed and others
- [ ] Personality presets, and traits saved per Bud
- [ ] Buds noticing, greeting and playing with each other, and avoiding overlap
- [ ] Climbing screen edges and sitting on windows
- [ ] Configurable interactions per character
- [ ] Sound effects, off by default
- [ ] Developer overlay with frame time, simulation time, textures and animations

## Phase 3: DeskBud Studio (in progress, started before phase 2 was finished)

- [x] Separate Studio process and the local connection to the runtime
- [x] Home, My Buds, Active Buds, Settings
- [x] Sidebar with sections, live Buds and quick switches; compact form for narrow windows
- [x] Search for pages, Buds, actions and settings (Ctrl+K)
- [x] Character Editor with undo and live preview: colours, parts, personality, motion, details
- [x] Random Buds, duplicating, deleting to the recycle bin, saving a picture
- [x] Saved changes appear on the desktop at once
- [x] Dark and light theme, accent colour, optional interface animations
- [ ] Copy and paste of parts, layers by drag and drop, drawing new parts
- [ ] Settings for audio and the editor, with the features they belong to
- [ ] Outfits

## Phase 4: creator tools (in progress)

- [x] Animation Studio: library, posing with the mouse, timeline, easing curves, onion skin, mirroring, effects, live preview
- [x] Animations in the Interact menu, on their own, or in place of a built-in action
- [ ] Animation Studio: inverse kinematics, bone limits, loop range, sound markers, conditional transitions
- [ ] Behaviour Editor and sandboxed Lua scripts
- [ ] Drawing Studio and image-based parts

## Phase 5: desktop ecosystem

- [ ] Furniture, toys and layouts
- [x] Packages for Buds (`.deskbud`) and animations (`.budanim`), with validation
- [x] Workshop page: sets of animations, adding from a file, saving to a file
- [ ] Packages: `.budwear`, `.budprop`, `.budbrain`, `.budscene`, `.budtheme`, and migrations between format versions
- [ ] Discover and Assets

## Phase 6: release

- [ ] Installers, automated builds, updates
- [ ] Native Wayland support where compositors allow it
- [ ] Accessibility and translations
- [ ] Steam Workshop (needs a Steamworks account and application id)
