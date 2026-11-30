# Visual bridge and audiovisual export (MG-130, MG-131)

MidiGenesis can export MIDI-derived timing and energy metadata for an external visualizer, and an optional
local audiovisual package (MIDI + WAV + visual metadata + manifest). Everything is offline, Qt-free
(`mg_core`) and has no external repository dependency.

> **Integration status.** No real VisualCore, projectM or video-encoder integration has been run. Neither
> VisualCore nor projectM is installed on the development host, nothing is downloaded, and no video is
> encoded. The interchange has been consumed only by the bundled sample adapter
> (`tests/oracles/visual_adapter.py`). The export manifest records this as
> `"integrations": {"visualcore": "not_performed", "projectm": "not_performed"}` and `"video": {"encoded": false}`.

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

`tests/oracles/visual_adapter.py` (Python standard library only) is the reference consumer. It refuses
unknown schema ids and versions, recomputes all times and the energy curve independently, and builds a
30 fps frame plan (section index, beat phase, energy), which is what a visualizer bridge would drive.
CTest: `oracle.visual_fixture`, `oracle.visual_av`, `oracle.visual_av_delayed`.

## How VisualCore or projectM could consume it (not implemented)

- **projectM:** projectM reacts to PCM audio. A host app would feed `preview.wav` through the projectM PCM
  input and use `visual_events.json` to drive preset changes at `sections[].startSeconds`, scale
  beat-sensitivity by `beats[].energy`, and trigger transitions on `downbeat` beats. Playback clock = WAV sample
  position divided by the sample rate.
- **VisualCore:** an adapter would map `tracks[].onsets` to per-role event channels (drums to pulses, lead to
  particles, etc.), `sections` to scene changes, and `energy` to a global intensity parameter.

Both need to be validated against the real projects before any compatibility claim is made.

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
