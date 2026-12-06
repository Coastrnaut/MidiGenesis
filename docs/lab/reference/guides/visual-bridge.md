# Visual bridge and audiovisual export (MG-130, MG-131, MG-296)

MidiGenesis can export MIDI-derived timing and energy metadata for an external visualizer, an optional
local audiovisual package (MIDI + WAV + visual metadata + manifest) and, since MG-296, a versioned per-frame
visualiser feed. Export is offline, Qt-free (`mg_core`) and has no external repository dependency.

> **Integration status.**
> - **projectM: observed (MG-296, opt-in).** A locally installed libprojectM 4.1.8 (built by the owner's
>   environment from the official source release, LGPL-2.1, outside the repository) was loaded at runtime by
>   `midigenesis_visualhost`, fed the rendered audio of a generated piece through the visual feed, and rendered
>   offscreen; frame counts, timings and checksums are recorded in `.autonomy/evidence/MG-130/real-projectm/` and
>   `.autonomy/evidence/MG-296/`. This is an observed integration fact only; no claim about visual quality.
> - **VisualCore: not performed.** VisualCore is not available on the development host.
> - **Video: not encoded.** No video encoder is bundled or invoked.
>
> The `av_manifest.json` written by `exportAudiovisual` keeps `"integrations": {"visualcore": "not_performed",
> "projectm": "not_performed"}`: it describes only what the package export itself did (format v1 is byte-stable).
> The timestamp alignment test (`oracle.visual_feed_alignment`, default suite) and the observed projectM run
> (CTest label `real-projectm`, opt-in) are separate results.

## API

`include/midigenesis/export/visual.h` (namespace `mg::exporter`):

| Function | Purpose |
|---|---|
| `Json visualEvents(const Composition&)` | Build the versioned interchange document. |
| `validateVisualEvents(const Json&)` | Validate schema id, exact version, required fields, monotonic times, ranges. |
| `exportAudiovisual(c, parentDir, name, AvOptions)` | Write `<parentDir>/<name>/` atomically (staged dir, renamed on success). |

## Interchange schema `midigenesis.visual-events`, version 1

Canonical JSON (sorted keys). All times come from the composition `TimeMap` (`tickToSeconds`), the same
conversion the offline renderer uses for note starts, so `sample = round(seconds * sampleRate)` lands on the
rendered note start.

| Field | Content |
|---|---|
| `schema`, `version` | `"midigenesis.visual-events"`, `1`. Consumers must refuse any other value. |
| `ppq`, `endTick`, `durationSeconds`, `title`, `generator` | Global timing. |
| `tempoMap[]` | `tick`, `seconds`, `microsPerQuarter` (exact MIDI value), `bpm`. |
| `meters[]` | `bar`, `tick`, `seconds`, `numerator`, `denominator`. |
| `beats[]` | `index`, `tick`, `seconds`, `bar`, `beatInBar`, `downbeat`, `energy` (0..1). |
| `sections[]` | `label`, `type`, `startBar`, `bars`, `startTick`/`endTick`, `startSeconds`/`endSeconds`, `targetEnergy`, `targetTension`. |
| `tracks[]` | `name`, `role`, `channel`, `program`, `muted` (not audible), `onsets[]` of `tick`, `seconds`, `durationSeconds`, `pitch`, `velocity`. |

Energy model: for each beat, the sum of onset `velocity/127` over audible tracks, divided by the largest
beat sum (all zero when there are no audible onsets). It is a density/velocity curve, not a loudness
measurement.

Checked-in fixture: `tests/fixtures/visual_events_v1.json` (tempo change 120 to 90 BPM, two sections, a muted
track). `test_visual` regenerates it into `build/.../artifacts/visual_events_v1.generated.json` and fails if
the output drifts; a schema change requires a new version number, not an edit of v1.

## Audiovisual export

`exportAudiovisual` writes:

- `composition.mid`: type-1 SMF of the composition.
- `preview.wav`: 16-bit stereo render from the original oscillator synth (`midigenesis-osc-v1`).
- `visual_events.json`: the interchange above.
- `av_manifest.json`: SHA-256 of the other three files, audio/MIDI parameters, and an alignment report.

The alignment report lists the first audible onset and every section start as `tick`, `seconds` and WAV
`sample`. The exporter measures the first non-silent rendered frame and refuses to export if it is more than
one sample from the declared onset. The independent adapter re-checks the 16-bit file: silence before the
declared sample and sound within 10 ms after it, tempo map equal to the MIDI tempo meta events, and every
time re-derived from ticks.

## Sample adapter

The C++ oracle `mg_oracle_visual` (tests/oracles/fileformat, C++ standard library only, MG-861) is the reference
consumer. It refuses
unknown schema ids and versions, recomputes all times and the energy curve independently, and builds a
30 fps frame plan (section index, beat phase, energy), which is what a visualizer bridge would drive.
CTest: `oracle.visual_fixture`, `oracle.visual_av`, `oracle.visual_av_delayed`.

## Visual feed `midigenesis.visual-feed`, version 1 (MG-296)

`midigenesis av FILE.mid|FILE.mgproj --dir DIR [--name NAME] [--fps N]` writes the MG-131 package and then
`visual_feed.json` next to it (API: `exportVisualFeed(avDir, fps)` in `include/midigenesis/export/visual_feed.h`).
The feed never overwrites an existing file and is not listed in `av_manifest.json`; instead it records the
SHA-256 of `preview.wav` and `visual_events.json`, so a changed file is detected (`verifyVisualFeedFiles`).

| Field | Content |
|---|---|
| `schema`, `version` | `"midigenesis.visual-feed"`, `1`; consumers refuse other values. |
| `fps` | 1..240 (default 30). |
| `audio` | `file`, `sha256`, `sampleRate` (8000..192000), `channels` (1..2), `samples` (per channel). |
| `events` | `file`, `sha256`, `schema`, `version` of the visual events document. |
| `frames` | smallest F with `start(F) >= samples`. |
| `frameClock` | `start(f) = floor(f * sampleRate / fps)`; frame f covers samples `[start(f), min(start(f + 1), samples))`. |
| `cueRule` | `sample = round(seconds * sampleRate)` (half away from zero, clamped to the audio) - the MG-131 alignment rule; `frame = floor(((sample + 1) * fps - 1) / sampleRate)`, i.e. the frame whose range contains the sample. |
| `sectionCues[]` | `index`, `label`, `type`, `tick`, `seconds`, `sample`, `frame`, `presetSlot`. |
| `beatCues[]` | `index`, `tick`, `seconds`, `sample`, `frame`, `bar`, `beatInBar`, `downbeat`, `energy`. |

All arithmetic is integer except the single rounding of `seconds * sampleRate`, so a consumer can re-derive every
value exactly. **Timestamp alignment test:** `mg_oracle_visual feed` (C++ standard library only)
re-derives all frame ranges from the WAV header and every cue from `visual_events.json`, checks the frames tile
the audio exactly and that section cues equal the `av_manifest.json` alignment points, with zero tolerance
(CTest `cli.av_package` + `oracle.visual_feed_alignment`). `core.visual_feed` covers the rules and negative cases.

## projectM host (MG-296, optional)

- **Driver (Qt-free core):** `driveProjectM(ProjectMApi, feed, pcm, options)` uses nine libprojectM 4.x C entry
  points held in a function-pointer table. Per frame it submits exactly that frame's samples
  (`projectm_pcm_add_float`), loads the section preset on its cue frame (`presets[k mod count]`, last cue in a frame
  wins, presets locked so projectM never switches on its own), renders and calls a per-frame callback. The
  instance is always destroyed.
- **Runtime loader (service layer):** `mg::qt::ProjectMLibrary::load(absolutePath)` accepts only an absolute path
  to a `.dll` PE image (validated before loading, so Windows never shows a "Bad Image" dialog; system error
  dialogs are also suppressed while loading), loads it with `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
  LOAD_LIBRARY_SEARCH_SYSTEM32` (never the current directory or PATH), resolves all entry points or names the
  missing ones, and records the file SHA-256 and reported version. There is no link-time dependency.
- **Host tool:** `midigenesis_visualhost probe --projectm ABS` and `midigenesis_visualhost render --projectm ABS
  --package AV_DIR --report FILE.json [--preset-dir DIR] [--frames N] [--width W] [--height H] [--sample-every K]`.
  It creates an OpenGL 3.3 core context on a never-shown window (libprojectM 4.1.8 renders into the default
  framebuffer), initializes the GLEW runtime that libprojectM uses on Windows, renders, reads back every Kth
  frame and the last, and writes a `midigenesis.projectm-run` v1 report (library path/SHA-256/version, GL strings,
  frames, per-frame ms min/median/p95/max, sampled-frame SHA-256 and non-blank pixel counts, preset loads).
  Pass = all requested frames rendered, at least one non-blank and at least two distinct sampled frames. Exit
  codes: 2 usage/path, 3 load, 4 package, 5 graphics, 6 criteria not met. Not installed by the package.
- **Opt-in test:** configure with `-DMIDIGENESIS_PROJECTM_LIBRARY=<absolute path to projectM-4.dll>` (and
  optionally `-DMIDIGENESIS_PROJECTM_PRESETS=<dir of .milk files>`), then `ctest -L real-projectm`. Without the
  option the tests are not registered; the default build and suite never need projectM or a graphics adapter
  (stub libraries `projectm_stub*.dll` exercise the loader in `test_projectm_loader`).
- **Acquisition (owner):** projectM is not downloaded by MidiGenesis. The verified host install is recorded in
  `.autonomy/evidence/MG-296/third-party-acquisition.md` (official release v4.1.8 source, LGPL-2.1, plus the
  official GLEW 2.3.1 Windows binaries); see `docs/licenses/dependencies.json`.

## VisualCore (not performed)

An adapter would map `tracks[].onsets` to per-role event channels (drums to pulses, lead to particles, etc.),
`sections` / `sectionCues` to scene changes, and `energy` to a global intensity parameter. VisualCore is not
available on the development host, so no compatibility claim is made.

## Research note: fractal-animation bridge (design only)

Goal: drive a procedural fractal renderer from the interchange without encoding video in MidiGenesis.

- Parameter mapping: section maps to a fractal family or palette (e.g. Mandelbrot or Julia), beat phase maps to
  a zoom/rotation step, energy maps to iteration depth or colour saturation, lead-pitch onsets nudge the Julia
  constant `c` along a path, drum onsets add short brightness pulses.
- Determinism: derive every parameter from the interchange plus a seed, so a frame `f` at `f / fps` seconds
  is reproducible and stays aligned to the WAV by the shared clock.
- Rendering stays outside `mg_core`: an optional external tool (GPU shader or CPU renderer) reads the frame
  plan and writes images. Muxing images and WAV into a video file would use a separately installed encoder
  chosen and licence-checked by the owner. No codec is bundled, invoked or claimed here.
- Open questions: frame budget at 4K, colour-space handling, and whether zoom precision needs
  arbitrary-precision arithmetic for long pieces.
