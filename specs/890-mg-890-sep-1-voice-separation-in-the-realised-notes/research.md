# Research: MG-890 sep/1 in the realised-notes cadence checker

All decisions below were fixed from text only: theory definitions version 2 V7, version 1 sections 2 and 11, the
MG-875 reference reading RD-V2-6, the MG-753 spec and contract, the seam contract and freeze record, and the R6-004
plans as written (instrument roles). No checker, seam, key or analyze output of any song was run or read for this
feature (research condition 1); the only results cited are research's own default-mode census, which motivated the
feature and sets its acceptance, not its parameters.

## R1. Line assignment

- Decision: a note's line is its pitch rank (highest first) among the track's positive-duration notes sounding at the
  note's onset (onset <= t < onset + duration); ties of equal pitch by note-list order (R-890-1).
- Rationale: V7 says "At each onset in the track the sounding notes are ranked by pitch, highest first; rank k is line
  k". The MG-875 reference (`separate()` in scripts/experiments/theory_reference/theory_reference.py, reading RD-V2-6)
  reads it the same way; product and reference must agree.
- Alternatives: re-ranking held notes at every later onset (a held note would change line mid-note, so a line would
  not be a voice; rejected); clustering by pitch proximity (not in the text; rejected).

## R2. Monophonic lines

- Decision: within a line a note ends where the line's next note begins (RD-V2-6).
- Rationale: version 1 section 2: "A voice is a monophonic line". V7 makes lines voices.
- Alternatives: keep full durations (a line could hold two pitches at once; the bass/top readings would be undefined).

## R3. Voice order

- Decision: lines replace their track in place, line 1 first; undeclared order is MG-753's mean-pitch order of the
  unseparated tracks (A3).
- Rationale: V7 "The lines take the track's place in role order, highest first". Computing the mean on unseparated
  tracks keeps the track order identical to MG-753 for every input.
- Alternatives: mean-pitch order of the lines among all tracks (could interleave a pad's lines with the melody,
  contradicting "take the track's place").

## R4. Bass and top on lines

- Decision: version 1 section 2 bass (lowest voice's pitch at the span onset, none when it rests; R28 tolerance as in
  MG-753) and section 11 top (highest voice's last onset in the final span, fallback at tf - 1) on the separated voices
  (R-890-2). MG-753 FR-018's polyphonic-track reading applies only without separation.
- Rationale: V7 separates "before any rule runs"; afterwards every voice is monophonic, which is exactly the input the
  version 1 rules assume. FR-018's reading was a stop-gap "until MG-874 item 2 lands".
- Alternatives: keep FR-018 readings under sep/1 (then sep/1 would change scope only and the findings would rest on an
  unseparated reading that the definitions replaced; rejected as not following the text).

## R5. Labeller input

- Decision: harmonic spans are labelled from the separated voices (shortened notes count only to the line's next
  onset); no labeller parameter changes.
- Rationale: V7 "split before any rule runs"; cad.type is a rule and the labeller is part of its realised mode.
- Alternatives: label from unseparated notes (two inputs for one rule; rejected for consistency with V7).

## R6. Scope and report fields

- Decision: with sep/1, `polyphonic_tracks` empty, no `diagnostic_polyphonic` flag, `separated_tracks` lists split
  tracks, `voice_separation: "sep/1"`; findings with a line as outer voice add `separation: "sep/1"`; with sep/1 every
  finding has `composition_tracks` [highest source, lowest source]. Default: no new field (byte identity).
- Rationale: V7 "Every finding on a separated line records separation: "sep/1""; MG-753 M10 lifts the polyphonic
  diagnostic once a declared, versioned separation step runs; MG-885 used the same additive, default-absent pattern.
- Alternatives: a new scope value such as `separated_tracks` (would break the seam consumer rule, which recognises
  `declared_voices` and `monophonic_tracks` as in scope; rejected).

## R7. Quantisation guard

- Decision: the guard reads the input notes before separation.
- Rationale: line shortening changes note ends, and the V1 guard reads ends; reading the input keeps `off_grid_notes`
  a property of the song, independent of the separation option.

## R8. Deviation record ordering

- Decision: deviation 3 is committed (reason, approval, contract change, E17 reference, no code map) before any code
  commit; its `code` map and `fixture_reports_sha256` are added in the last commit.
- Rationale: ledger acceptance "seam deviation 3 is recorded with the owner's approval before any implementation
  commit"; the freeze script takes the code map from the last deviation that has one, so the intermediate state keeps
  passing on unchanged code; the code hashes can only be known at the end.
- Alternatives: one deviation entry at the end (violates the acceptance ordering); deviation 3 (approval) plus
  deviation 4 (code) (adds a chain link and a second approval without new content; rejected).

## R9. Count pin in the freeze script

- Decision: change `NOT _ndev EQUAL 2` to 3 (MG-885 pin) and add a planted case: deviation 3 with its owner approval
  replaced fails against MG-760's start. The governance pass expression's self-test count rises by one.
- Rationale: research's MG-885 check notes the pin is deliberate: "that change would have to update the test".

## R10. Shared helper with MG-877

- Decision: one public sep/1 helper in checkers_harmony.h; if MG-877 lands first, MG-890 reuses its helper after the
  line-assignment fixtures pass on it; a differing rule is reported, never adopted.
- Rationale: one definition, one implementation; MG-885 and MG-877 share `snapOnsetPre1` the same way.

## R11. R6-004 plans

- No parameter is taken from them: separation applies to any overlapping voice track, so no role list or overlap
  threshold is needed. Research's census names the chord roles (KEYS, GUITAR, PIANO, PAD, CHORDS); the acceptance test
  checks those tracks appear in `separated_tracks`.
