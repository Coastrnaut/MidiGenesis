# RP-215 Declared vs realised structure: comparison rule (fixed before the run) and report

Written 2026-12-10 ~19:45 EST by a research agent, outcome blind. Base commit 23c675bff. Spec:
`specs/rp-215-declared-realised-structure/`. Scope file: `rp215-scope.tsv` beside this file.

Ledger acceptance (verbatim): "Scope file of songs and the comparison rule committed (sha) before the run; declared
form vs realised sections compared on every song in that scope file".

**Fixed part.** This file above "## Report", and the scope file's dev rows, are fixed when the research lead commits
them. After that commit they are never edited; a change is a dated deviation note in "## Deviation notes", and the
original text stays. Adding MIDI-lane rows to the scope file by the rule of section 2, in a commit of its own before the
comparison runs, is not an edit.

**Outcome blind.** Written without reading any run folder, cells file, MidiGenesis-out content, lane-log result field,
rulings-2026-12-10.md or holdout path. Run only after T6 (research's release of RC1 results); MIDI-lane rows also after
the MIDI lane closes. Offline, 0 USD, on copied released or bin-root binaries named with their sha256 by a later scoped
brief; never a gate or slot build. No quality claim: agreement with the declared form only.

## 1. Sources

| Source | Where | Use |
|---|---|---|
| steer.md 844e3741f §8 | item 6 | scope |
| steer12-6-research-input.md | rows 22 (l.28) and 25 (l.30); §5 step 5 (l.133) | merge of R-9 declared vs actual form and R-11c energy arc, "one actual-event model and one fixture set" |
| E03, E65 | docs/lab/round6/experiments-r6.md (design text only) | not repeated: parameter and energy adherence; form is not an E03 parameter |

## 2. Scope rule

- Dev rows: the 4 album fixtures in `rp215-scope.tsv`, compiled at seed 7301 by the run binary.
- MIDI-lane rows: every song in the MIDI lane's index (at its committed sha) that has both a kept plan .mgl and a kept
  .mid, one row each, stratum `midi_frozen` or `midi_optimised` by build, with both sha256 values. A song with only one
  of the two files gets a row with status `no_plan` or `no_mid`.
- Every scope row gets a report row (rows in = rows out).

## 3. Declared form

Read from the plan's SECTION lines in file order: name, TYPE, bars, ENERGY. Start bar of section i = 1 + the sum of the
bars of the sections before it. A section of 0 bars is dropped from the declared list and counted. Repeated names are
kept as separate sections in order. No ENERGY on any section: M4 is "not declared".

## 4. Realised-event model (one model for every measure)

From the exported MIDI only, using the file's own tempo and meter map to place bars:
- per bar b: onsets(b) = number of note-on events with velocity > 0; vel(b) = mean velocity of those note-ons (0 if
  none); tracks(b) = the set of tracks with at least one note-on in b;
- **realised boundary** at bar b (b > 1) when tracks(b) differs from tracks(b - 1), or when onsets(b) differs from
  onsets(b - 1) by at least 30% of the larger of the two; consecutive boundary bars inside a 2-bar window keep the first;
- **realised segments** = the bar ranges between realised boundaries;
- **energy** of a bar range = (mean onsets per bar) x (mean vel over the range's note-ons) / 127.

## 5. Measures

Declared boundaries = start bars of declared sections 2..n. A declared boundary is **hit** when a realised boundary lies
within +/- 1 bar of it.

| Id | Measure | Formula | Pass |
|---|---|---|---|
| M1 | Order and count | realised segment count = declared section count, and each realised segment length in order equals the declared length within +/- 1 bar | both true |
| M2 | Section length | per declared section: realised length = distance between the realised boundaries hit at its start and end (song start and end count as hit); a section whose start or end is not hit fails | every section within +/- 1 bar |
| M3 | Boundary hit rate | hits / declared boundaries | >= 0.75 |
| M4 | Energy order | Spearman rank correlation between declared ENERGY and realised energy computed over each declared section's bar range (ties: average ranks) | >= 0.5, when at least 3 distinct ENERGY values are declared; else "not declared" |

## 6. Planted cases (checked before any scope row)

The rule is tested on two hand-written realised-bar tables against one declared form, so the expected values are fixed
now and do not depend on the product. Declared form for both: INTRO 4 bars ENERGY 0.2; VERSE 8 bars 0.4; CHORUS 12 bars
0.7; OUTRO 6 bars 0.9 (declared boundaries at bars 5, 13, 25).

| Case | Bars | onsets per bar | vel | tracks |
|---|---|---|---|---|
| T-pass | 1-4 | 8 | 50 | PAD |
| T-pass | 5-12 | 16 | 64 | PAD, BASS |
| T-pass | 13-24 | 32 | 80 | PAD, BASS, DRUMS |
| T-pass | 25-30 | 40 | 96 | PAD, BASS, DRUMS, ARP |
| T-fail | 1-4 | 40 | 96 | PAD, BASS, DRUMS, ARP |
| T-fail | 5-16 | 32 | 80 | PAD, BASS, DRUMS |
| T-fail | 17-24 | 16 | 64 | PAD, BASS |
| T-fail | 25-30 | 8 | 50 | PAD |

Expected values:

| Case | M1 | M2 | M3 | M4 |
|---|---|---|---|---|
| T-pass | pass (4 = 4; lengths 4, 8, 12, 6) | pass (all differences 0) | 3/3 = 1.00 pass | rho = 1.0 pass (energies 3.15, 8.06, 20.16, 30.24) |
| T-fail | fail (lengths 4, 12, 8, 6) | fail (VERSE end at 13 not hit) | 2/3 = 0.67 fail | rho = -1.0 fail (energies 30.24, 20.16, 12.09, 3.15) |

If either case gives any other pass/fail result for a measure, that measure is **void** for the run (reported void,
never a pass or fail on scope songs).

End-to-end sanity case E2E (reported as a finding, does not void a measure): the plan below, compiled at seed 7301, is
expected to pass M1-M4 because each section has its own track set. Its syntax is checked with `mgl validate` first; a
syntax-only fix before any scope row is a deviation note.

```text
MGL 1
COMPOSITION "RP215 E2E"
KEY C_MAJOR
TEMPO 120
METER 4/4
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.2; HARMONY h }
SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.4; HARMONY h }
SECTION CHORUS 12 BARS { TYPE CHORUS; ENERGY 0.7; HARMONY h }
SECTION OUTRO 6 BARS { TYPE OUTRO; ENERGY 0.9; HARMONY h }
HARMONY h { C | F | G | C }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER A2..E4 }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER E1..F#2; SECTIONS VERSE, CHORUS, OUTRO }
TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS; SECTIONS CHORUS, OUTRO }
TRACK ARP { ENGINE arp_evolving; ROLE ARPEGGIO; REGISTER C6..C7; SECTIONS OUTRO }
```

## 7. Failures and strata

- A missing, unreadable or hash-mismatched plan or MIDI: the row stays, with status and reason.
- A crash or timeout of any step: technical failure with exit code, listed.
- Tables: dev; midi_frozen; midi_optimised. No number combines them or uses RC1.

## Deviation notes

*None.*

## Report

Status: **open (blocked: T6; MIDI-lane rows also blocked on the MIDI lane close)**. Rule sha and scope sha: *(research
lead commit)*. Run log: *(path)*. Binaries: *(path, sha256)*.

Planted cases: T-pass *( )*, T-fail *( )*, E2E *( )*; void measures: *( )*.

### dev

| song_id | M1 | M2 | M3 | M4 | Status / reason |
|---|---|---|---|---|---|
| D1 | | | | | |
| D2 | | | | | |
| D3 | | | | | |
| D4 | | | | | |

### midi_frozen

*One row per scope row; empty until the run.*

### midi_optimised

*One row per scope row; empty until the run.*

Rows check: report rows *( )* = scope rows *( )*.
