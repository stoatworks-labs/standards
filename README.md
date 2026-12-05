# standards

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. In Resolume on macOS it's only been
> driven through Arena's REST API: v0.1.1 loads in Arena 7.29, and its six presets are listed,
> recalled exactly and drawn there as stills on a test picture, never watched moving. On
> Windows v0.1.0 passed the fleet Arena gate; v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped). On macOS
> it's also loaded by [oxbow](https://github.com/stoatworks-labs/oxbow), which is a real FFGL
> host but isn't Resolume. Everything else is measured by an offline harness that drives the
> real plugin class in a headless GL context and reads each claim back out of the picture,
> with nineteen negative controls to prove each check can fail. The details are under
> [Status](#status).

A field-store standards converter, PAL to NTSC and back, as an FFGL effect for
[Resolume](https://resolume.com) Arena and Avenue. It brings back the stutter, the double
images and the soft picture every transatlantic feed used to have, for anyone who's been
missing them.

![A test card through a 625/50 to 525/59.94 conversion: a moving white bar shown twice at half strength, a moving disc with combed edges, fine horizontal lines turned into a soft beat pattern](docs/hero.png)

<sub>One frame, rendered by `sttest`, the offline harness, rather than captured from
Resolume. The defaults: 625/50 → 525/59.94, two fields in time, four taps in space,
woven onto the host's raster.</sub>

<!-- downloads:start -->

## Download

**[v0.1.1](https://github.com/stoatworks-labs/standards/releases/tag/v0.1.1)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`standards-0.1.1-macos-universal.dmg`](https://github.com/stoatworks-labs/standards/releases/download/v0.1.1/standards-0.1.1-macos-universal.dmg) | 269 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`standards-macos-universal.zip`](https://github.com/stoatworks-labs/standards/releases/latest/download/standards-macos-universal.zip) | 225 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`standards-0.1.1-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/standards/releases/download/v0.1.1/standards-0.1.1-windows-x86_64-setup.exe) | 267 KB |
| x64 · .zip archive | [`standards-windows-x86_64.zip`](https://github.com/stoatworks-labs/standards/releases/latest/download/standards-windows-x86_64.zip) | 141 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/standards/releases](https://github.com/stoatworks-labs/standards/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## The one idea

Until the 1990s, a programme crossing the Atlantic went through a box that turned
625-line, 50-field pictures into 525-line, 59.94-field ones. It had a store of a few
fields and it **interpolated**, twice:

- **in time:** each output field is made from the input fields either side of it,
  weighted by where it falls between them;
- **in space:** each output line is made from nearby lines of the field being read.

Neither interpolation knows anything about motion. The clip here becomes fields of
the source standard at that standard's own instants, and everything else follows.

## What falls out

None of this is painted on:

- **The judder cycle.** 50 into 60 is 5 into 6, so the weights repeat every six
  output fields and something moving smoothly advances in a stutter six fields long.
  At 59.94 the cycle also creeps, by 0.005 of a field every six.
- **Double images**, where an output field lands midway between two input fields and
  blends them. Drop/Repeat trades them for a repeated field; Four Field for a
  sharper, ringing blend.
- **The soft look**, from few vertical taps across interlaced lines: each output
  line is made only from the lines that exist in the field being read, which are two
  frame lines apart. Softness adds the older boxes' vertical pre-filter.
- **Motion compensation, crudely.** Block vectors between the two fields either side
  remove the judder on a pan and tear wherever a block holds two motions, which is
  how the first motion-compensated converters looked.

### The honest limit

The input is progressive, so a source field is the nearest host frame sampled onto
the standard's lines, the way a camera with a shutter would, rather than a field that
was shot. Nothing reads a real interlaced stream. Horizontal resolution is the host's
own; only the lines and the time base are converted. The converter has a latency of
two source fields, as a real one had. The display shows destination fields at host
frames, so 50 fields on a 60 Hz host picks up the display's own 5-in-6 cadence on
top of the conversion's, which is true of any 50 Hz picture on a 60 Hz screen.

[![Standards — a field-store PAL to NTSC converter for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=YZPxcWpllA0)

*[Watch it](https://www.youtube.com/watch?v=YZPxcWpllA0) (51 seconds, at 60 fps):
the default conversion's six-field judder and combing, Bob and its double images,
Drop/Repeat against Linear against Four Field, Motion Comp smoothing a pan and tearing at
a tank, the vertical taps and Softness on fine lines, and Native Lines. The pans are exact
moves built by the render script, because the demo clips are 30 fps. It's all the plugin's
own output. An FFGL plugin doesn't have a window to film, so the footage comes from this
repo's offline harness (`sttest --pipe`, driven by a cue sheet) rather than a screen
recording, and the clips are Resolume's bundled demo media.*

## Controls

| Group | |
| --- | --- |
| **Conversion** | Direction (625/50 > 525/59.94, 525/59.94 > 625/50, 625/50 > 525/60, Same (no conversion)), Temporal (Drop/Repeat, Linear, Four Field), Vertical Taps (1, 2, 4, 8), Motion Comp. |
| **Display** | Show As (Weave, Bob), Output Size (Native Lines, Host). |
| **Look** | Softness, Mix. |

The temporal apertures: Drop/Repeat takes the nearest source field (a tie repeats
the earlier); Linear the two either side, weighted by distance; Four Field four
fields through Catmull-Rom. The vertical filters: nearest line, linear, Catmull-Rom,
and an eight-tap Lanczos, each on the lines of the field being read. Native Lines
shows one output row per destination line, centred; Host scales the destination
frame to the host's height.

## Presets in Resolume's preset menu

From v0.1.1, Resolume's own preset menu (the dropdown at the top of the effect's
panel) has six presets for SW Standards. Standards has no Preset control, so all
six are Arena-only. Each sets Direction, Temporal, Vertical Taps, Motion Comp, Show
As and Softness:

- **PAL to NTSC Classic**: the defaults. 625/50 into 525/59.94, Linear, four taps,
  Weave, Softness 0.25.
- **Early Field Store**: the same direction with two taps and Softness 0.75:
  double images and a soft picture.
- **Drop and Repeat Stutter**: Drop/Repeat, one tap, Softness 0. No double images,
  a hard stutter instead, and the crunchiest vertical picture.
- **Four Field Sharp**: Four Field and eight taps, Softness 0. The sharpest blend
  in time and in space, with a faint ringing on moving and hard horizontal edges.
- **Motion Compensated**: the defaults with Motion Comp on. A pan smooths out, and
  a block holding two motions tears.
- **NTSC to PAL**: the defaults the other way, 525/59.94 into 625/50.

`presets/arena.json` has the exact names and values; the
[user guide](docs/USER-GUIDE.md) says what each control does.

There's nothing to install: the first time Arena or Avenue loads Standards, it
writes them into `Documents/Resolume Arena/Presets/Video Effects/SW Standards/`
(Avenue's own folders in Avenue) before Resolume reads that folder. Loaded anywhere
but Resolume, it writes nothing. No preset touches Output Size (that's your
framing), Mix or Arena's Opacity. Standards only replaces a preset it wrote and
you haven't changed: edit one and yours stays, delete one and it stays gone.
Delete the `SW Standards` folder to get them all back, or set
`STOATWORKS_ARENA_PRESETS=off` to stop it writing anything.

## Status

**v0.1.1, and still early days.** v0.1.0 came out on 23 September 2026. v0.1.1
adds the presets above, and:

- Adding it no longer causes a short stall. Creating the effect ran a shell
  command (4.9–7.8 ms); it now takes 10–43 µs and touches no disk, and the log
  works whatever your home folder's name contains (an apostrophe used to stop it).
- It gives Resolume's drawing state back exactly as it found it, and Resolume's
  own blend and upload settings no longer change its picture. Before, it could
  draw nothing at all: a host that left a pixel-upload buffer bound made every
  allocation of the field store fail.
- The field timing follows Resolume's clock exactly from the first frames.
  Before, it could start a few milliseconds out (or jump up to half a second on a
  host that sends seconds), and Resolume drawing the same moment several times,
  for its preview, its output and its thumbnails, could move it.

**macOS, v0.1.1 in Resolume Arena 7.29**: Resolume has only driven it through
its REST API. It loads, and every one of the six presets is listed under SW
Standards and recalls exactly the values `presets/arena.json` asks for, read back
through the API. Each was drawn there as a still on a test picture; none was
watched moving, so the judder, and the fixes above, are proven by the harness, not
in Resolume.

### Measured offline, on macOS

`tools/verify.sh` passes on this Mac (M4 Max, macOS 26.4.1) against a fresh
universal Release build, running every rendered check at **two rasters**, 320×180
and 1280×720; the same checks also pass at 333×187 and 1920×1080. From v0.1.1 it
also runs the rendered checks again at 320×180 as Resolume clocks a plugin:
SetTime in milliseconds from a clock a day old, the unit left to the plugin's vote,
every frame drawn three times. What it shows:

| check | result |
| --- | --- |
| `--weights` | every destination field's weights, read out of the picture, are where the time geometry puts them: 772 fields over six direction/aperture cases, worst 4.9e-4 against one half-float ULP. 50 → 60 repeats **bit for bit** every six fields (123 pairs Linear, 121 Four Field); 50 → 59.94 creeps **0.004997** per six-field cycle against 0.005 over 120 pairs |
| `--judder` | a bar at 4 and 8 px a field lands at the stated positions **exactly**; at 2.3 and 7.3 px within 1.7e-4 px; Drop/Repeat shows 4 repeats where the geometry states 4 (one in six); Linear's two components carry the stated weights |
| `--lines` | marked host rows land on exactly the output rows the geometry says, both directions and Same, at host and native size, all four parity pairs; the impulse response matches every stated tap at 960 and 1,152 destination lines per tap count (worst 4.6e-4); 3,036 zone-plate fits of G(f) per phase class sit within a quarter of their derived tolerance |
| `--same` | 78 frames at 60 fps, woven from the nearest host frames: **0** bytes differ; the store is the identity at 1, 2, 4 and 8 taps, bit for bit |
| `--mc` | a 3 px/field pan with Motion Comp steps 2.5 px a field within 0.5 px (spec: 1 px) as one image; without it the step strays 2.5 px; an occlusion tears by 0.72 inside the predicted blocks and matches the ideal to 4.9e-4 outside them |
| `--resize` | the raster doubled mid-run; fields shown after it from fields captured before it carry the stated weights |
| `--repeats` | from v0.1.1: each instant drawn three times, and sent in Resolume's milliseconds through the unit vote, is the reel drawn once in seconds, **byte for byte**: four settings at 60 and at 50 fps, 96 frames each. v0.1.0's clock differed in 5 of the 8 |
| `--glstate` | from v0.1.1: a host state that is none of the defaults (blend, scissor, depth test and culling on, its own program, vertex array, buffers and textures on six units, a pixel-pack buffer bound, odd pixel-store values, and in one of two runs a pixel-unpack buffer bound) comes back unchanged from InitGL, 96 frames with a resize among them, and DeInitGL; no frame fails, and **0** bytes of the picture differ from a clean context's. Under v0.1.0 48 of the 96 frames failed |
| Resolume's clock | from v0.1.1: `--weights`, `--judder`, `--lines`, `--same`, `--mc` and `--resize` pass again with `--host-ms --repeat 3` at 320×180 |
| `--offline` | the first constructor takes **10–43 µs** (bound 1 ms) and makes no log folder; the first log line makes it, through a path with a quote in it too (v0.1.0: 4.9–7.8 ms, and nothing logged under a quoted path); the plugin's apertures and filters against the stated geometry to 1e-12; a six-day millisecond host clock makes the same fields as a fresh one on 3,000 frames; the unit vote, three draws an instant, moves the field clock by exactly the host's frame on every new instant, the frame it settles on included (within 1.8e-11 s; v0.1.0's was up to 0.30 s out on a seconds host), and by nothing on a repeat; names within 16 characters |
| `--negative` | nineteen perturbed models — swapped weights, 59.94 as 60, floor for nearest, parity ignored, Catmull-Rom detuned, capture at-or-before, vectors unapplied or reversed, a resize that re-primes, a float clock, a clock where every draw counts, the host's GL state left as the passes left it — each **fails** its check |
| Arena presets | from v0.1.1: the preset XML compiled in is what `presets/arena.json` says (the preset kit's `build . --check`) |
| mutation | one character of the shipped GLSL (`first + t` → `first - t` in the convert pass) was caught by `--lines` (14 checks) and `--same` (2), then reverted |
| `tools/sweep.py` | all **8** controls measurably change the picture |
| shaders | all 8, as the plugin compiles them, through `glslc` |
| `--pipe` | 2.5 frames in, exactly 2 out; an unknown cue refused (2); a failed render and a closed stdout each exit 1 |
| the bundle | universal (`x86_64 arm64`), exports `plugMain`, ad-hoc signs; `oxbow` reports `SW Standards` / `ST01` / `effect` and renders 120 frames through `plugMain` |

Render cost at the defaults, best of three runs of 60 frames after a warm-up,
`glFinish` both sides, on a GPU shared with other work: **0.12 ms** at 720p,
**0.19 ms** at 1080p, **0.42 ms** at 4K. With Motion Comp, which adds a block search
per source pair: **0.77 ms** at 720p, **1.04 ms** at 1080p, **1.81 ms** at 4K. macOS
figures only.

### Not established

**In Resolume on macOS it's only been driven through Arena's REST API** (above):
it loads, and its presets list, recall and draw as stills. Everything in the table
was compiled, rendered and measured offline against the real plugin class in a
headless CGL context, plus an `oxbow` load. How it looks on footage, how eight
controls read in Arena's inspector, the judder in Arena's own window, and what
Arena's clock does to the field schedule over a long session are all untested.

On Windows, v0.1.0's CI build passed the fleet Arena gate 9 of 9 on win-lab (Resolume
Arena 7.27.1, Mesa llvmpipe, no GPU, 2026-09-24): it loads from Extra Effects, registers
as `SW Standards` / `ST01` / effect, all 14 host controls match the declaration, every
control moves the picture, it renders, and Arena's log stays clean. The gate's picture is
a still, though, so the judder itself wasn't seen there, which for a plugin that exists
to judder is a bit of a gap. Software rendering says nothing about a GPU or about speed.
v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).

There's no OpenFX port, and it wasn't in scope for 0.1.0 or 0.1.1. There's a
[user guide](https://stoatworks-labs.com/software/standards/guide/). The
[browser demo](https://standards-demo.stoatworks-labs.com/) runs the plugin's own
shaders, but its CPU half (the field schedule, the temporal weights and the vertical
filter table) is a hand port to JavaScript, and nothing checks a port but a reader.

## Build

Needs CMake 3.15+, a C++17 compiler, and the FFGL SDK submodule.

```bash
git clone --recursive https://github.com/stoatworks-labs/standards
cd standards
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cmake --install build     # into ~/Documents/Resolume Arena/Extra Effects
```

macOS builds are universal (Apple Silicon + Intel) by default; add
`-DCMAKE_OSX_ARCHITECTURES=arm64` for a faster dev build. Windows needs GLEW via vcpkg.

## Building and testing

The offline harness renders the real plugin class headlessly, on a synthetic clock
fast enough to put every field instant on a host frame:

```bash
./build/sttest --out /tmp/frame.png --size 1920x1080   # the moving card
./build/sttest --list                                  # every control, kind and default
./build/sttest --weights --judder --lines              # each claim, measured
./build/sttest --same --mc --resize
./build/sttest --repeats --glstate                     # three draws an instant; the host's GL state
./build/sttest --weights --host-ms --repeat 3          # any check as Resolume clocks it
./build/sttest --negative                              # and the checks can fail
./build/sttest --offline                               # what needs no GL (CI), --construct first
./build/sttest --bench                                 # 720p, 1080p and 4K
python3 tools/sweep.py                                 # no control is silently dead
tools/verify.sh                                        # all of it, on a fresh universal build
```

Every check takes `--size`; run it at 320×180 as well as the raster you care about.
Footage goes through the real shaders with `--pipe`, in the fleet's frame format:

```bash
ffmpeg -i in.mov -f rawvideo -pix_fmt rgba - \
  | ./build/sttest --pipe --size 1920x1080 --fps 60 --script cues.txt \
  | ffmpeg -f rawvideo -pix_fmt rgba -s 1920x1080 -r 60 -i - out.mov
```

The presets in Resolume's menu are written by hand in `presets/arena.json`.
`arena_presets.py build .`, from the fleet's preset kit
(stoatworks-backend/resolume-presets), turns that into the XML under
`presets/arena/`, which is committed and compiled into the plugin, and
`tools/verify.sh` checks it is current.

See [`CLAUDE.md`](CLAUDE.md) for the full command reference and
[`AGENTS.md`](AGENTS.md) for the model and the traps.

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT — see [LICENSE](LICENSE).
