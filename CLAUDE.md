# standards

A field-store standards converter — 625/50 to 525/59.94 and back — as an FFGL
**effect** for Resolume Arena/Avenue. C++/GLSL, CMake MODULE → universal `.bundle`
(macOS) + Windows `.dll`. MIT.

Read `AGENTS.md` before changing the field arithmetic (`Model.*`), the schedule, the
vertical filter table or the display.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Universal (what ships, and what `verify.sh` builds): `cmake -B build-universal -DCMAKE_BUILD_TYPE=Release`
- Build: `cmake --build build --parallel 4`
- Install into Arena: `cmake --install build` — **not run from a session**, it writes
  into `~/Documents/Resolume Arena/Extra Effects`
- Render a frame offline: `./build/sttest --out /tmp/f.png --size 1920x1080`
- Set anything by name: `--set "Direction=1" --set "Temporal=2" --set "Motion Comp=1"`
  (0..1 for sliders, the element index for options)
- List parameters, kinds, defaults and ranges: `./build/sttest --list`
- The exact GLSL the plugin compiles: `./build/sttest --dump-shaders DIR`
- Footage through the real shaders — **`--pipe`**, raw RGBA frames in, raw RGBA frames
  out, with `--size WxH`, `--fps N` (frame n is clocked at n / fps, default 60; the
  conversion is a function of time, so this matters) and an optional `--script` of
  `frame Parameter Name value` cues, linearly interpolated between a name's cues and
  held before the first and after the last — an option index interpolated passes
  through the options between, so key a cut two cues a frame apart. A cue naming no
  parameter exits 2 before any frame; a partial frame at the end of stdin ends the
  stream with exit 0; a failed render or a closed stdout exits 1 (SIGPIPE is
  ignored so a closed stdout is a failed write, not a 141):
  `ffmpeg … -f rawvideo -pix_fmt rgba - | ./build/sttest --pipe --size 1920x1080 [--script cues.txt] | ffmpeg …`

## Verify
- Everything: `tools/verify.sh` (fresh universal build + glslc + the offline checks +
  every rendered check at 320x180 AND 1280x720 + the rendered checks again in
  Resolume's clock (`--host-ms --repeat 3`) at 320x180 + the --pipe contract + the
  sweep + the bundle and oxbow + the Arena presets, ~50 s)
- Each output field's levels are its temporal weights; 6-field cycle; 59.94 creep:
  `./build/sttest --weights`
- The repeat pattern and the double image, whole-pixel and fractional: `./build/sttest --judder`
- Marked lines land where the geometry says; impulse and zone-plate response are the
  stated taps': `./build/sttest --lines`
- Same, Drop/Repeat, one tap is the fielded input byte for byte: `./build/sttest --same`
- Motion Comp smooths a pan and tears where predicted: `./build/sttest --mc`
- The field store survives a resize: `./build/sttest --resize`
- The host's habits (Arena 7.29), GL: `--repeats` (three draws an instant, and
  Resolume's ms through the vote, = the reel drawn once, byte for byte; four settings
  at 60 and 50 fps), `--glstate` (a dirtied host, unpack buffer bound and not, through
  InitGL, 96 frames with a resize, DeInitGL: every item handed back, no frame fails,
  the picture a clean context's)
- `--repeat N` (any mode) draws every frame N times at one SetTime; `--host-ms` sends
  SetTime in milliseconds from 88,113,550 and leaves the unit to the vote (its wall
  clock paced with the frames). verify.sh runs weights, judder, lines, same, mc and
  resize with `--host-ms --repeat 3` at 320x180
- `--construct` (no GL): the process's FIRST constructor under 1 ms and no log
  folder; the first log line makes it, through a path with a quote in it. `main()`
  runs it before anything else constructs a `Standards`
- The checks can fail: `./build/sttest --negative` (12 rendered) and
  `--negative-offline` (7), 19 in all; one perturbation verbosely:
  `./build/sttest --lines --perturb 2` (bits in `Model.h`; 1024 leaves the host's GL
  state, 2048 is the clock where every draw counts and the switch is a jump)
- No GL (what CI runs): `./build/sttest --offline` = `--construct --model --clock
  --names` and the offline negative controls
- Every rendered check takes `--size WxH`; CI runs them at 320x180 with `--allow-no-gl`
- Shaders through glslc: `tools/check-shaders.sh build/sttest`
- No dead controls: `python3 tools/sweep.py` (`--size WxH`, `--jobs N`)
- Render cost: `./build/sttest --bench` (best of three, with and without Motion Comp)
- What a host sees: `~/Projects/resolume/oxbow/build/oxbow probe build-universal/Standards.bundle`
- The demo's shaders are still the plugin's: `python3 demo/tools/check_shaders.py`
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout)

## Arena presets
- SW Standards (`presets/arena/Video Effects/SW Standards/`) has six, all Arena-only
  (there is no Preset control): PAL to NTSC Classic, Early Field Store, Drop and
  Repeat Stutter, Four Field Sharp, Motion Compensated, NTSC to PAL. Ledger `ST01`
  (`arena_presets_embed(standards_core … ST01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both:
  the build only embeds the XML. Choices are by option NAME, looked up in
  `presets/arena-schema.json`.
- `keep`: Output Size, Mix, Opacity. The About block is never carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a
  running Arena; redo it when a control changes. `check` and `shots` need Arena
  restarted on the new build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the
  kit's `sync.sh`; edit the master. The constructor calls `installBundled`, which
  writes only inside Arena/Avenue, once per process, and never deletes: keep preset
  names stable once shipped.

## Notes
- **The CPU decides every number, the GPU every pixel.** `Model.cpp` holds field
  positions (exact rationals: p_j = 5j/6 for 50 → 60), temporal weights and the
  vertical filter; `Schedule.cpp` decides which fields happen on a host frame. A
  wrong weight is a C++ fix; a wrong line is usually a table fix, not a GLSL one.
- **Never sample between rows.** Every read is `texelFetch` at an integer coordinate
  computed in integers; every buffer is Nearest. Two rows of a frame are two moments.
- **Buffers hold lines top-first**: texel row i is line i. Only the capture and the
  display know GL's row 0 is the bottom.
- **The harness never re-types the model.** Standards, kernels (Catmull-Rom in
  Hermite form) and the time/line geometry are stated in `sttest` from the
  definitions; it reads the plugin through the picture, plus read-only hooks for which
  field is on show and for the field store itself.
- **No per-frame clock clamp.** The harness drives 600 frames a second so field
  instants are host frames; a delta is believed unless it is backwards or over 0.5 s.
- **Repeat draws:** Resolume draws every instant 2+ times at one SetTime. In
  `Clock::Update`, before the vote, a step under `kRepeatSeconds` (0.0005; raw units
  until the unit is known) moves nothing, not the clock and not the vote's
  baseline, for up to `kMaxRepeats` (8) in a row; more is a stopped clock.
- **The frame the unit is settled on steps by the host's own frame** (the one the
  vote just measured), never across the two clocks: their difference is the host's
  origin, which is anything.
- **The harness's declared clock never meets the vote.** Anything about the vote or
  the switch needs `--host-ms` (or `--clock`, which paces the vote's wall clock with
  `SetWallForTest`).
- **`HostGLState` (`GLState.h`)** wraps InitGL, ProcessOpenGL and DeInitGL: the
  host's state saved on entry and restored on every return (framebuffers, viewport,
  clear colour, colour mask, blend/depth/scissor/cull, program, VAO, array buffer,
  units 0-5, pack/unpack buffers, pixel store), and blend, depth, scissor and cull off,
  no pixel buffer bound, for the passes. **A host's bound pixel-unpack buffer makes
  every store allocation fail**: the store never exists and every frame fails.
  `--glstate` dirties all of it first.
- **Never call `diag::init` from the constructor** (it writes the build line):
  InitGL calls it, and the folder (mkdir(2), never a shell) and the file wait for the
  first line logged. The constructor touches no disk; the one exception is the preset
  installer inside Arena/Avenue, whose logger calls `diag::init` itself.
- **A resize carries the store**: `resizeStore` resamples every held field to the new
  width. A direction change empties and re-primes it.
- **`Perturb` bits are test hooks**, always 0 in the plugin.
- **Parameter names must be unique** — `--set` and the sweep find them by name.
- `SetParamInfo` clamps a STANDARD default into 0..1; options are mapped by index in
  `Controls.cpp` (an option's range reads back 0..1).
- Override `SetTextParameter` to return FF_SUCCESS for the About block, or no host can
  instantiate the plugin at all.
- `standards_core` is an OBJECT library, not STATIC — the plugin registers itself from
  a file-scope constructor nothing references by name.
- `FFGLScopedFBOBinding.h` is not in the umbrella header; include `<ffglex/FFGLScopedFBOBinding.h>`.
- macOS build must be universal. Verify with `lipo`, never the build log.
- FFGL id is `ST01`, display name `SW Standards`.
- Public at https://github.com/stoatworks-labs/standards, released v0.1.0
  (2026-09-23); v0.1.1 next (the Arena presets and the host fixes).

## Not done yet
- **In Resolume on macOS, only driven through REST**: v0.1.1 loaded in Arena 7.29, all
  six presets listed and recalled exactly (`arena_presets.py check`) and drawn as stills
  (`shots`), never checked moving. Everything numeric is measured offline on macOS,
  plus an `oxbow` load. On Windows, v0.1.0's CI build met Arena 7.27.1 in the fleet
  gate on win-lab (software rendering); see the README's status. v0.1.1 on Windows:
  Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).
- Never seen on footage, only on synthetic cards.
- No OpenFX port, no Preset control (the six presets are Arena-only).
- **The browser demo's CPU half is a port**: the field schedule, temporal weights, vertical taps and clock are a hand port of `Model.cpp`, `Schedule.cpp`, `Controls.cpp` and `Clock.cpp`, and nothing checks it. Change any of those and change `demo/plugin.js` by hand. v0.1.1's repeat guard and clock switch are not ported (the page declares seconds and draws once, so neither arises).
- `StoatworksAbout.h` and `ATTRIBUTIONS.md` are generated by stoatworks-backend's
  sync-about.py and sync-attributions.py; edit them there.

## Browser demo

`demo/` is the page at **standards-demo.stoatworks-labs.com**, deployed from
`wrangler.toml` with `cf-run npx wrangler deploy` — no build step; what is
committed is what is served. `demo/vendor/` is copied in by
`~/Projects/infrastructure/stoatworks-backend/resolume-demo/sync.sh standards` and is not
a place to edit. The shaders in `demo/plugin.js` must stay the plugin's:
`python3 demo/tools/check_shaders.py` (run by `tools/verify.sh`). Serve it locally
with `python3 -m http.server` in `demo/`. See AGENTS.md, *The browser demo*.

## Diagnostics

`source/Diag.{h,cpp}` — log file only, no crash handler (this runs inside Resolume).
The folder and file are made on the first line logged (InitGL's), never by the
constructor.

    ~/Library/Logs/standards/standards.YYYY-MM-DD.log        (macOS)
    %LOCALAPPDATA%\standards\logs\standards.YYYY-MM-DD.log   (Windows)
