# RP-218: REAPER comparisons (protocol, not run)

Written 2026-12-10 ~19:30 EST by a doc-only research agent, outcome blind (no run exists; no run folder, cells file,
lane-log result field or rulings file read). Spec: `specs/rp-218-reaper-comparisons/`.

- **Source**: steer.md 844e3741f §8 "Research order after T6 ($0)" item 9; §3 "No manual DAW steps: REAPER work is
  automated only". Origin rows: N2', IDEA-08, IDEA-09, IDEA-11 (steer.md 93335f23b rows 8, 45, 46, 48;
  `steer12-6-research-input.md` §1 row 48, §5 item 10).
- **Status**: protocol, not run. Exploratory, $0.
- **Blockers**: T6; MG-1156 (DAW sandbox and writer receipt); MG-1090 (REAPER stage); MG-1157 for C6; MG-1158 for C7;
  the owner's REAPER install and licence decision (steer §10). Nothing is bought or installed under this feature.
- **Operator**: the lead (Windows operator) runs the scripted host steps and sends the receipts; research compares
  from the receipt files only.

## 1. Rules

- **Automated only.** Every outcome comes from an MG-1156 receipt. A step that would need a person to click, type or
  listen makes the row `not_run (manual step needed)`. Manual steps in this feature: 0.
- **Outcome labels** (exactly one per row): `match`; `mismatch (cause)`; `export_not_host`; `not_run (reason)`.
- **Mismatch causes** (closed list): host rounding; host import setting; export defect; receipt defect; unknown.
- **Writer fallback**: if MidiGenesis writes the file itself (no host readback), the row is `export_not_host`. It is
  never a host result.
- **Tolerances**: note events (pitch, channel, onset tick, duration tick, velocity) exact after rescaling to the
  export's ticks per quarter note; tempo map as seconds at every bar line, within 1 ms; time signatures exact. A
  tolerance is never changed after a run value is seen.
- **Receipt fields read**: host build; script sha256; input file sha256; output file sha256 list; time EST. A receipt
  missing any of these makes the row `not_run (receipt incomplete)`.
- **Host builds**: each row records the host build; rows from different host builds go in separate tables, never
  pooled.
- **Inputs**: synthetic fixtures F01-F12 first. MIDI-lane derivatives only from a named, hashed list the lead sends
  after the MIDI lane closes; one table per build (frozen / optimised) and T2 cell; never pooled with the fixtures.
- **Version rule**: this list is fixed by the research lead's commit; that sha goes in the Report header before the
  first row. An edit after that is a new dated version with a new sha; rows already run stay under the old version.
- **Claims allowed**: "the automated REAPER readback matched / did not match the export under rule Cn" for the named
  fixtures and host build. Not allowed: musical quality, any other host, "tested in Live", audio equality.

## 2. Comparisons

| Id | Origin | Compared fields | Tolerance | Receipt source | Blocker beyond T6 |
|---|---|---|---|---|---|
| C1 | N2' | Note events per track: pitch, channel, onset tick, duration tick, velocity (as multisets per track) | exact after ppq rescale | MG-1156 | MG-1156, MG-1090, owner |
| C2 | IDEA-08 | Tempo map: seconds at every bar line from song start (tempo integral) | within 1 ms per bar line | MG-1156 | MG-1156, MG-1090, owner |
| C3 | IDEA-08 | Time signature events: bar index and meter | exact | MG-1156 | MG-1156, MG-1090, owner |
| C4 | N2' | Track count, track names, track order | exact | MG-1156 | MG-1156, MG-1090, owner |
| C5 | N2' | Song end position (last event end tick and its bar-line seconds) | ticks exact; seconds within 1 ms | MG-1156 | MG-1156, MG-1090, owner |
| C6 | IDEA-09 | Take-lane offsets and loop-source identity of every take | offsets exact in ticks; identity exact | MG-1157 | MG-1157 |
| C7 | N2' | Stem set equals the pack roles (names and count); latency and gain policy fields present | exact set; fields present | MG-1158 | MG-1158 |
| C8 | IDEA-11 | C1-C5 on the stress fixtures F07-F12 | as C1-C5 | MG-1156 | MG-1156, MG-1090, owner |

## 3. Fixtures (synthetic, defined now; files made at run time)

Files come from the MG-1156 fixture step or are written as research MGL test songs; their sha256 values go in the
Report before the first comparison. F01-F06 reuse E07's export event classes; F07-F12 are host-only stress cases.

| Id | Event class | Definition |
|---|---|---|
| F01 | single track, constant tempo | one track, 120 bpm, 4/4, 8 bars of quarter notes, one pitch per beat |
| F02 | multitrack | four tracks (drums on channel 10, bass, chords, melody), 4/4, 16 bars |
| F03 | tempo changes | three tempo changes at bar starts (90, 140, 72 bpm), 4/4, 12 bars |
| F04 | meter changes | 4/4 to 3/4 to 7/8 at bar starts, 12 bars |
| F05 | velocity and duration range | velocities 1 and 127 and between; durations from 1 tick to 4 bars |
| F06 | track names | names with spaces and non-ASCII letters; empty name on one track |
| F07 | overlapping same pitch | two notes of the same pitch and channel overlapping on one track |
| F08 | zero-length note | note-on and note-off at the same tick |
| F09 | tempo and meter at one tick | a tempo change and a meter change at the same tick, mid-song |
| F10 | events after end | a note ending after the last bar line of the declared song |
| F11 | running status | an export using running status for consecutive note events |
| F12 | long file | 64 tracks or 200 bars (whichever the MG-1156 fixture step supports), constant tempo |

## 4. Report (empty until the run)

- List sha (research lead's commit of this file): {list_sha}
- Host build(s): {host_builds}
- Fixture hashes: F01 {sha} · F02 {sha} · F03 {sha} · F04 {sha} · F05 {sha} · F06 {sha} · F07 {sha} · F08 {sha} ·
  F09 {sha} · F10 {sha} · F11 {sha} · F12 {sha}
- Manual steps: {n} (must be 0). USD: {n} (must be 0).

| Comparison | Fixture | Host build | Receipt (script sha, output sha, time EST) | Outcome |
|---|---|---|---|---|

Derivative tables (one per build and T2 cell): none until the lead's list arrives.

Wording check: {date EST, checker, "every sentence within §1 Claims allowed" / removed sentences}.
