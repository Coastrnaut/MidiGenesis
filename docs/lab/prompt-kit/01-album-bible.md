# K1 Album bible

**Purpose.** One call that fixes the identity every track inherits: concept, tempo band, key set, harmonic signature,
instrument palette with a whole-mix register layout, and 2-3 album motifs written as MGL THEMEs (L12). The owner
approves it before anything else runs.

**Provider.** Claude (one call, high leverage, ~1 repair turn). Qwen may be asked for a second opinion with the same
prompt; it never replaces the Claude bible. Why: the bible is read by every later stage, so one good call is worth
more than volume; Claude handled structured MGL reliably in MG-607.

## Prompt

System:
```text
You plan an original album for MidiGenesis, an offline MIDI composition tool. You write the album bible only:
no songs, no notes beyond the album motifs. Never imitate an artist, a band or an existing song, and never quote
existing melodies. Answer with one JSON object that matches the contract below and nothing else.

Rules:
- Tempo band: a range of at most 40 BPM. Key set: 3 to 5 related keys written TONIC_MODE (e.g. D_MINOR).
- Harmonic signature: a short chord shape in roman numerals (e.g. bVI-bVII-i) that tracks may reuse.
- Palette: 4 to 8 parts, each with a role (LEAD, BASS, PAD, PIANO, CHORDS, ARPEGGIO, STRINGS, BRASS, DRUMS),
  a GM program and a REGISTER band. Plan registers for the whole mix: bands may touch but not overlap except
  LEAD with one accompaniment part. Bass lowest note E1. Accompaniment parts need at least 24 semitones.
- Album motifs: 2 or 3, each 1 to 2 bars in 4/4, MGL MOTIF and RHYTHM tokens. Each bar must sum to a whole
  note. Strong beats (1 and 3) on chord tones of the signature's first chord; 60-75% of moves are steps.
{{OWNER_CONSTRAINTS}}
```

User:
```text
Album brief: {{ALBUM_BRIEF}}
Number of tracks: {{N_TRACKS}}
Optional mood words: {{MOOD_WORDS}}
Reply with the album bible JSON only.
```

## Output contract (`mg.lab.album_bible/1`)
```text
{
  "schema": "mg.lab.album_bible/1",
  "title": string <= 64,
  "concept": string <= 400,                       // words only, no artist names
  "tempo_band": [int lo, int hi],                 // 40..220, hi - lo <= 40
  "meter_default": "4/4" | "3/4" | "6/8",
  "key_set": [ "D_MINOR", ... ] (3..5),
  "harmonic_signature": { "romans": "bVI bVII i", "use": string <= 160 },
  "palette": [ { "part": NAME, "role": ROLE, "program": 0..127, "register": "E1..G2" } ] (4..8),
  "motifs": [ { "name": "ALB_A", "motif": "D4 F4 E4 R A4", "rhythm": "1/4 1/8 1/8 1/4 1/4",
                "bars": 1|2, "character": string <= 120 } ] (2..3),
  "transforms_allowed": ["TRANSPOSE","INVERT","RETROGRADE","AUGMENT"]
}
```

## Facts to pre-compute and inject
None required. Optionally `{{OWNER_CONSTRAINTS}}`: role default ranges (bass 28..67, lead 36..96, pad 36..96,
strings 28..103, brass 34..84, piano 21..108, chords 28..103, arpeggio 48..96) so the palette passes the gate.

## Guards (offline, in order)
1. JSON parses; schema fields and counts as above.
2. Keys parse as MGL KEY; romans resolve in the first key (compile a throwaway `HARMONY sig { ... }` with
   `mgl validate`).
3. Each motif: wrap in a 1-section stub plan, `mgl validate`; bar sums equal the meter; strong-beat chord tones
   >= 0.9 against the signature chord (lab `fit.py` logic); stepwise 0.6-0.75 is a soft warning for 1-bar motifs
   (too few intervals to measure).
4. Palette registers inside role default ranges; accompaniment width >= 24 semitones; `bi_*`-compatible bass
   width >= 15; pairwise band overlap reported (warning, not error).
5. Text scan: no artist, band or song names (owner-maintained deny list + "in the style of", "like <Name>").

## Repair turn (max 1)
```text
Your album bible was rejected by these checks:
{{FAILED_CHECKS}}            // one line each: code, field, measured value, required value
Fix only those fields and return the complete JSON again. Keep every field that passed unchanged.
```

## Budget
Input ~0.9k tokens (no model reference needed), output ~0.6-0.9k. Repair adds ~1.5k in / 0.8k out.

## Failure modes from our evidence
- Register bands set part by part collide (synthwave 0.46 -> 0.66 before a whole-mix layout; songs/TRIAL.md).
- Bass registers below E1 pass validation and silently fail the gate (songs2 error 3).
- Accompaniment widths of 19 semitones fail compile (`groove.infeasible`, `accompaniment.infeasible`).
- Motifs drafted as chord outlines (stepwise ~0.30) -> arpeggios, not tunes (songs/TRIAL.md finding 1).
- Cross-track motif reuse is not measurable yet (EP-9); until then the album check is manual.
