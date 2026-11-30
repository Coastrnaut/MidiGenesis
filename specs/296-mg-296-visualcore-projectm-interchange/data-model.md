# Data model: MG-296

## VisualFeed (`midigenesis.visual-feed`, version 1)

| Field | Type | Rule |
|---|---|---|
| `schema`, `version` | string, int | exact `"midigenesis.visual-feed"`, `1`; other values refused |
| `fps` | int | 1..240 |
| `audio` | object | `file` (`preview.wav`), `sha256`, `sampleRate` (8000..192000), `channels` (1..2), `samples` (per channel, > 0) |
| `events` | object | `file` (`visual_events.json`), `sha256`, `schema`, `version` (1) |
| `frames` | int | `ceil(samples * fps / rate)` = smallest F with `floor(F * rate / fps) >= samples` |
| `frameClock` | string | `"start(f) = floor(f * sampleRate / fps); end(f) = min(start(f + 1), samples)"` |
| `cueRule` | string | `"sample = round(seconds * sampleRate) (half away from zero) clamped to [0, samples - 1]; frame = floor(((sample + 1) * fps - 1) / sampleRate), i.e. the frame f with start(f) <= sample < start(f + 1)"` |
| `sectionCues[]` | array | `index`, `label`, `type`, `tick`, `seconds`, `sample`, `frame`, `presetSlot` (= index) |
| `beatCues[]` | array | `index`, `tick`, `seconds`, `sample`, `frame`, `bar`, `beatInBar`, `downbeat`, `energy` |
| `integration` | object | `visualcore: "not_performed"`, `projectm: "see host report"` (feed itself performs nothing) |

Validation: ordering (cue samples non-decreasing), each cue `start(frame) <= sample < end(frame)`, ranges.

## ProjectMApi
Function pointer table (C ABI): `create`, `destroy`, `setWindowSize`, `pcmAddFloat`, `loadPresetFile`,
`setPresetLocked`, `renderFrame`, `getVersionComponents`, `pcmGetMaxSamples`. All required.

## DriveOptions / DriveReport
Options: `maxFrames` (0 = all), `width`, `height` (16..8192), `presets` (paths), `afterFrame(frame)` callback
(returns Status; error aborts). Report: `version` (`major.minor.patch`), `framesRendered`, `samplesSubmitted`,
`presetLoads[]` (`frame`, `section`, `preset`).

## Host report (`midigenesis.projectm-run`, version 1)
`library` {`path`, `sha256`, `version`}, `glew` {`initialized`, `result`}, `gl` {`version`, `renderer`, `vendor`},
`package` {`dir`, `feedSha256`}, `width`, `height`, `fps`, `framesRequested`, `framesRendered`,
`frameMs` {`min`, `median`, `p95`, `max`}, `totalMs`, `samples[]` {`frame`, `sha256`, `nonBlankPixels`},
`distinctSampleHashes`, `presetLoads[]`, `pass` (bool), `note` (no quality claim).
