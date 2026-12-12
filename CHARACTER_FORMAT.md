# Character format (version 1)

A character is a folder of JSON files. Bub, in `resources/characters/bub`, uses exactly this format and is the best example to copy.

| File | Required | Contents |
| --- | --- | --- |
| `manifest.json` | yes | Identity and format version |
| `rig.json` | yes | Components, artwork and drivers |
| `animations/*.json` | yes | Animation clips, any number of files |
| `character.json` | yes | Which clips are used for which action |
| `physics.json` | no | Weight, bounce, squash and stretch |
| `personality.json` | no | Trait values |
| `behaviours/default.json` | no | What the character does on its own |

The easiest way to make a character is the Character Editor in DeskBud Studio, which reads and writes this format. To add one by hand, put its folder in the `characters` folder of the DeskBud data directory (`%LOCALAPPDATA%\DeskBud\characters` on Windows) and restart DeskBud. It then appears under **Spawn Bud** in the tray menu. If something is wrong, DeskBud reports every problem in the first faulty file, with the location of each one.

Characters contain data only. They cannot run code.

## Units

Distances are in rig units: one unit is one pixel at 100% size. The origin is the point on the floor between the feet, `x` points right and `y` points **down**, so a head sits at a negative `y`. Angles are degrees, clockwise. Times are seconds. Colours are `#rrggbb` or `#rrggbbaa`.

## manifest.json

```json
{ "formatVersion": 1, "id": "yourname.character", "name": "Pip", "creator": "You", "version": "1.0.0", "description": "..." }
```

`formatVersion`, `id` and `name` are required. DeskBud refuses characters made for a newer format.

## rig.json

`palette` names the main colours: `"palette": { "body": "#ffffff", "cheeks": "#ff9db4" }`. Wherever a colour is expected you can write `"$body"`, or multiply terms to derive a shade, as in `"$body*#ddd7ea"`. Studio shows the palette as the character's colours, so one change recolours every part that uses it.

`size` is the resting width and height. `components` (1 to 256) are drawn from low to high `order`.

| Field | Meaning |
| --- | --- |
| `id` | Required and unique; no dots |
| `parent` | Component it is attached to |
| `position`, `rotation`, `scale`, `opacity` | Resting transform, relative to the parent |
| `order` | Draw order |
| `hidden` | `true` leaves the component and everything attached to it out |
| `look` | `[x, y]` offset when the character looks fully right and down |
| `interactive` | Counts as part of the clickable silhouette |
| `groundFade` | Stays on the floor, fading out by this height; used for shadows |
| `spring` | Swings with movement: `direction`, `frequency` (Hz), `damping`, `response`, `limit` (degrees) |
| `shape` | Artwork, see below; leave out for invisible pivots |

A shape is either an ellipse, `"ellipse": [radiusX, radiusY]` with an optional `"centre"`, or a `"path"` of 2 to 256 points. A point is `[x, y]` (smoothed automatically, unless `"smooth": false`) or `[x, y, inX, inY, outX, outY]` with Bezier handles relative to the point. `"closed": false` makes a line.

- `fill`: a colour, a gradient, or a list of them. Gradients are `{ "type": "linear", "from", "to", "stops" }` or `{ "type": "radial", "focus", "stops" }`, with stops written `[0..1, colour]`.
- `stroke`: `{ "width", "colour" }`.
- `morphs`: named alternative outlines with the **same number of points** as the base shape. An ellipse has four points. Animations blend towards them, which is how Bub's eyes close and mouth opens.

`drivers` add one value to another after animation: `{ "source": "eye_left.morph.closed", "target": "pupil_left.opacity", "factor": -1.6 }`.

Components named with `_left` and `_right` are swapped when the character faces the other way.

## animations/*.json

Each file holds clips keyed by name; names must be unique across all files.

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

Clip fields: `duration`, `loop`, `fadeIn`, `fadeOut`, `priority` (a clip is not replaced by one of lower priority), `interruptible`, `suppressBlink`, `strideLength` (distance covered per cycle, so feet match walking speed), and `fps` (the frames the Animation Studio snaps to, 30 by default; playback is always as smooth as the screen allows).

Track names are `component.property` or `component.morph.name`. Properties are `x`, `y`, `rotation`, `scaleX`, `scaleY`, `skewX`, `opacity`, `red`, `green` and `blue`. Values are relative to the resting pose: offsets add, while scale, opacity and colour multiply, so their neutral value is 1.

Keys are `[time, value]` or `[time, value, easing]`, where the easing shapes the movement towards the next key. A single number holds one value. Easings: `linear`, `step`, `in`, `out`, `inOut` (default), `back`, `anticipate`, `elastic`, `bounce`, `spring`, four Bezier numbers `[x1, y1, x2, y2]`, or `{ "damping", "oscillations" }`.

Events: `jump:speed`, `squash:amount`, `hearts:n`, `stars:n`, `dust:n`.

## character.json

`actions` maps action slots to a clip name or a list to choose from at random. Only `idle` is required. DeskBud uses `idle`, `walk`, `run`, `rise`, `fall`, `tumble`, `held`, `land`, `sit`, `sleep`, `fallAsleep`, `wake`, `blink`, `poke`, `pokeAnnoyed` and `emotion.*` (`happy`, `excited`, `playful`, `curious`, `bored`, `tired`, `sleeping`, `annoyed`, `sad`, `surprised`). Any other slot can be used by the menu and behaviours.

- `fallbacks`: slot to use when another is missing, such as `"run": "walk"`.
- `menu`: entries of the Interact menu, `{ "action", "label" }`.
- `blink`: `minInterval`, `maxInterval`, `doubleChance`.
- `interaction`: `draggable`, `pettable`, `pokeable`, `petRegion` (share of the height, from the top), `gazeRange`, `doubleClick` (action slot).

## physics.json

`halfWidth`, `halfHeight`, `gravity`, `airResistance`, `friction`, `bounciness`, `maxSpeed`, `minBounceSpeed`, `acceleration`, `uprightFrequency`, `uprightDamping`, `swingDamping`, `jellyFrequency`, `jellyDamping`, `impactSquash`, `fallStretch`, `lean`, `maxSquash`. Defaults and descriptions are in `engine/physics/BodySimulation.h`.

## personality.json

`{ "traits": { "energy": 60 } }` with values from 0 to 100, where 50 is average. Traits: `energy`, `curiosity`, `affection`, `mischief`, `laziness`, `confidence`, `sociability`, `clinginess`, `clumsiness`, `playfulness`, `irritability`, `independence`.

## behaviours/default.json

```json
{ "behaviours": [ { "id": "stroll", "kind": "wander", "weight": 1.5, "speed": 60, "cooldown": [6, 18], "traits": { "energy": 0.6 } } ] }
```

Kinds: `idle`, `wander`, `action`, `sit`, `sleep`, `followCursor`. Whenever a character finishes something, every behaviour that is not cooling down gets a score, and one is picked with a chance proportional to it. The score starts at `weight`. Each entry in `traits` scales it: an influence of 1 doubles it at trait value 100 and nearly removes it at 0. `tiredness` from 0 to 1 favours low energy and from 0 to -1 favours high energy. `duration` and `cooldown` are `[min, max]` seconds, and `actions` lists the slots an `action` behaviour chooses from.

## Sharing

DeskBud Studio saves and opens two kinds of file. Both are ordinary ZIP archives.

| File | Contents |
| --- | --- |
| `.deskbud` | A character: the files listed at the top of this page |
| `.budanim` | A set of animations: `manifest.json` and one or more `animations/*.json` |

The manifest of a set has the same fields as that of a character. When a set is added to a Bud that lacks one of the parts its clips move, that movement is left out, so sets work best with the part names Bub uses. An archive may also hold a `thumbnail.png`, which is ignored. Any other file makes DeskBud refuse the whole package.

Installed sets are folders in `animations` in the DeskBud data directory, next to `characters`.
