# Contract: adherence instrument (MG-668, R6-007)

Command family `mg.studio.cli/1` (R6-061, docs/lab/reference/cli/studio-cli.md) and the read-only MCP tool `evaluate.adherence`.
Offline, read-only, deterministic, 0 USD. One builder in mg_core (`adherenceInstrumentJson`,
include/midigenesis/analysis/brief_adherence.h) serves both routes; it wraps `promptAdherence`,
`evaluateStructureAdherence`, `estimateKey` and `melodyChordFitByTrack` and changes none of them.

## Invocation

```text
midigenesis_ws studio adherence --plan PLAN [--brief BRIEF.json] (--score FILE | --input FILE | --project DIR) [--json]
midigenesis_studio_core studio adherence --plan PLAN [--brief BRIEF.json] (--score FILE | --input FILE) [--json]
```

- `--plan` (required): the song's MGL plan (text or MGL JSON). Declared TEMPO (first), METER (first), KEY and SECTIONs
  are its targets; it is compiled once with seed 1 for its chord map (seed independent) and, without sections, its
  length.
- `--brief` (optional): JSON, either a `midigenesis.r6.brief_targets.v1` sidecar (tests/fixtures/r6/brief-targets.schema.json;
  `stated_in_text` is copied into each plan_vs_brief field) or a `midigenesis.brief/1` object (tempo, key, meter,
  duration_seconds, sections; a prompt text is compiled offline). Without it the report has no `plan_vs_brief`.
- `--score FILE` is the song (same as `--input FILE`: .mgl/.json realised with `--seed`, default 1, .mid/.midi, .mgproj);
  with `--project` or `--input` it is refused (`studio.usage.song`, 2).
- No `midigenesis` alias: the legacy `midigenesis adherence` verb is unchanged.
- MCP: `evaluate.adherence` takes `plan` (MGL text, <= 256 KiB); with it the brief (`brief` or `mgl`) is optional and
  the result adds `instrument` (the same report without `inputs`). Without `plan` the tool is unchanged. Tool count
  unchanged.

## Field rules

Every field: `{given, requested, actual, pass, margin, unit, tolerance}`; `margin` = actual minus requested; `pass` and
`margin` are null when the requested side does not give the field (`given: false`) or the field is not estimable
(`reason`). A null field never fails.

| Field | plan_vs_brief (plan vs brief, both declared) | score_vs_plan (song vs plan) | margin unit |
|---|---|---|---|
| tempo | abs(margin) <= 0.5 BPM | the wrapped promptAdherence `tempo` item (same 0.5 BPM rule) at tick 0 | BPM |
| metre | exact | the wrapped promptAdherence `meter` item, bar 0 | quarter notes per bar |
| key | declared tonic and mode family equal | notes-only realised key (below) | semitones of tonic distance, shortest way, -5..6 |
| length | abs(margin) <= 1 bar (brief/1 duration: within one bar's seconds) | song bars vs plan bars (sum of SECTION bars), abs(margin) <= 1 | bars (seconds) |
| sections | count equal and bars equal by order | count equal and the wrapped evaluateStructureAdherence `section.exists`/`section.bars` items | sections |
| chords | - | each plan chord equals the song chord sounding at its start tick (root and pitch-class set) | mismatching chords |

"Tempo exact" (clarify Q1) is the 0.5 BPM allowance of the shipped rule: a MIDI file stores whole microseconds per
quarter note; a planted change of 1 BPM or more always fails. Song bars: the bar of the song's end tick, rounded up
inside a bar. Section labels are reported (`label_match`, case folded, space = underscore) and never decide a verdict.
Mode family: minor = minor, aeolian, harmonic_minor, melodic_minor; major = major, ionian; other modes are their own.

## Key evidence

- `realised_key`: `estimateKey(song, KeyEvidence::NotesOnly)`; `{evidence: "notes_only", key, confidence (the profile
  correlation), rule}`. It is the only key evidence of a verdict: the song's declared key and its chord map are never
  read (a chord-map-only or declared-key-only change leaves it unchanged; core.r6_adherence_planted).
- Rule (`keyVerdictNotesOnly`, MG-1054): a major/minor plan key needs tonic and mode family equal (`tonic_and_mode`);
  another mode needs the tonic equal and the scale pitch-class set of the estimate equal to the plan mode's set
  (`tonic_and_pitch_class_set`), because the estimator has only major and minor profiles (it cannot tell a mode from its
  relative major). The status is `met` or `violated`; `ambiguous` when the estimate is tied (reason `tie`, with
  `tied_keys`) or when the tonic's thirds hold less than 0.05 of the weighted note time (reason `third_poor`); and
  `not_estimable` when there is no estimate (no pitched note or a flat distribution). Only `met` passes.
- `shipped`: `estimateKey(song, KeyEvidence::NotesAndFinalChord)` (bass weighted 2.0, 1.25 boost on the last chord-map
  root), `label: "shipped"`; reference only, decides nothing.
- `declared_key`: the song's declared key, reference only.

## Chord fit

Per pitched, non-drum track (`melodyChordFitByTrack` rules): `chord_tone_time`, `strong_beat_chord_tones`,
`in_scale_time`, `pass` = chord_tone_time >= 0.5, `margin` = chord_tone_time - 0.5. The threshold is
`uncalibrated`; chord fit is descriptive and not part of the outcome (`in_outcome: false`). Without a chord map:
`pass`/`margin` null, `reason: "no chord map"`.

## Outcome

`outcome` = `pass` when no judged field of plan_vs_brief or score_vs_plan fails, else `fail`; `failed_fields` lists
`<part>.<field>` sorted. A fail is a verdict with exit 0.

## Errors (studio exit-code table, no new codes)

| Code | Exit | When |
|---|---|---|
| `studio.usage.params` | 2 | `plan` missing or a parameter outside the catalog schema |
| `studio.usage.song` | 2 | `--score` with `--project` or `--input`; no song |
| `studio.io.plan`, `studio.io.brief` | 3 | file missing, unreadable or too large (plan 256 KiB, brief 1 MiB) |
| `studio.parse.brief` | 4 | brief not JSON or not a valid brief (message carries `adherence.brief.*`) |
| `studio.validation.plan` | 5 | plan does not load or compile (message carries `adherence.plan.*`) |
| `ws.import.*` | 3/5 | the `--score` file cannot be read or realised |

## Output privacy

`inputs.plan` / `inputs.brief` hold `{file: last path component, sha256}` only; no directory, no credentials.
