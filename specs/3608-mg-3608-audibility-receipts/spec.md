# Feature Specification: Audibility receipts for low velocities (MG-3608)

**Feature Branch**: `feat/mg-3608-audibility`

**Created**: 2026-12-16

**Status**: Draft

**Input**: Priority tool request from the Music session; owner decision 108 option A (a velocity below a note's old
minimum is allowed only with a REAPER proof per instrument, key and velocity: peak above -60 dBFS and usable loudness)
and owner decision 110 (2026-12-16), which ratifies the pass rule: maximum EBU R128 momentary loudness >= -55 LUFS, at
least 3 momentary frames above -60 LUFS, window from the attack to min(gate, 3 s) (replaced by owner decision 138, below), peak > -60 dBFS, both thresholds
recorded as parameters. Design input: the Music session's proof-cell note (cell mode for synthetic single-note probes,
a configurable working root, the window and loudness changes). Alignment note: the receipt becomes stage 4 (sound
evidence) of a later unattended-review controller, so it carries a schema version, the frozen setup identity and an
optional repeat noise floor, and stays open to later fields.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Refuse unproven low velocities (Priority: P1)

The Music session widens a title's dynamics. Before a candidate MIDI replaces its parent, it runs the candidate check.
Every note whose velocity is below the parent's minimum on the same track and written key (or on a key the parent
never plays) is a new low velocity; the check refuses the candidate unless each one has a passing receipt for that
exact cell on the same template.

**Why this priority**: it is the guard decision 108 asks for; without it a widened title may hold inaudible notes.

**Independent Test**: cli.audibility and analysis.audibility_new_lows on synthetic MIDI.

**Acceptance Scenarios**:

1. **Given** a candidate that lowers organ key 47 from 40 to 20 and no receipts, **When** the check runs, **Then** the
   outcome is `refused`, the note is listed with reason "no receipt for this cell" and the cell list is written.
2. **Given** a passing receipt for that cell, **When** the check runs, **Then** the outcome is `ok`.
3. **Given** a passing receipt only on another template, **When** the check runs, **Then** the outcome is `refused`
   and the reason names a different template.
4. **Given** a passing receipt on the same template name and sha but another kit/FX state (Music evidence 12-16:
   kit-funk2.RPP went from 40 to 45 plug-in states on 12-15; sessions move strips and a high-pass), **When** the check
   runs, **Then** the outcome is `refused` and the reason names a different kit/FX state.

### User Story 2 - Render proof cells in REAPER and receipt them (Priority: P1)

The Music session plans a cell list under an operator permit, runs the REAPER host script, which renders each cell as
one note on the pinned template with the cell's controller context and title mix, then turns the raw measurements into
receipts.

**Why this priority**: receipts are the only way to satisfy the check.

**Independent Test**: cli.audibility with a simulated render (the WAV and measurement the script would write).

**Acceptance Scenarios**:

1. **Given** a permit whose sha256 is not in `MG_AUDIBILITY_PERMIT`, expired, more than 2 h ahead or naming another
   cell list or template, **When** planning, **Then** it is refused (exit 7) and nothing is written.
2. **Given** a working root inside `build/funk-coordination`, **When** planning, **Then** it is refused (exit 7).
3. **Given** a render of an organ note whose CC11 plateau is 243-289 ms after the attack, gate 1.99 s, **When**
   receipted, **Then** a -48.7 dBFS note passes, -56.8 and -59.3 dBFS notes fail, and none is unavailable.
4. **Given** the same cell and measurement, **When** receipted again, **Then** the receipt is the same file, byte
   identical apart from `created_utc`, and nothing new is written.

### User Story 3 - Never pass what was not measured (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a cell whose window ends before the CC11 plateau, or whose plateau is unknown, **When** judged, **Then**
   the verdict is `unavailable`, never `pass`.
2. **Given** the 351-event calibration's floor readings (strings key 98 and trombone key 73 at the -180 dBFS floor;
   organ keys 37 and 47 with a 1.99 s gate and only 0.6 s rendered), **When** judged as recorded evidence, **Then** each
   is `unavailable`, as the calibration reported.

### Edge Cases

- Digital silence (-180 dBFS) is a range limit, not a level: `unavailable`.
- Render shorter than the window, noisy pre-roll (above -60 dBFS), readback problems (missing lane, offline plug-in,
  wrong emitted key or velocity, attack time error above 0.5 ms), a REAPER version other than the cell's, a template
  file changed since planning, or a render not bound to the plan's permit: `unavailable`.
- Full-scale samples: `fail` (clipping).
- A note with a gate under 0.3 s cannot reach 3 frames and fails under the ratified rule.
- Receipts that disagree for one cell, or recorded-only receipts: the check refuses.
- A receipt file whose name is not the sha256 of its body is ignored and counted as invalid.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A cell names the template (project sha256, kit/FX state sha256, REAPER version), the title and its mix
  sha256, the track, the written key, the trigger key, the velocity, the gate, CC7, CC11 and bend at the attack, the
  CC11 curve inside the note, the CC11 plateau time (or unknown) and the articulation keyswitch (or none). Its id is the
  sha256 of its canonical form. Cells may be synthetic probes; nothing requires them to exist in a supplied title.
- **FR-002**: `studio audibility plan` checks the operator permit (sha256 in `MG_AUDIBILITY_PERMIT`, offline, expiry
  within 2 h, naming the cell list sha256, count and template), the template, kit and mix identities of every cell and
  the absence of a lease, and writes the job list into the working root; the root is never inside
  `build/funk-coordination`.
- **FR-003**: `tools/daw/audibility_probe.lua` runs inside REAPER (the Music session starts it); it refuses without the
  matching permit or with a lease present, holds `lease.lock` and appends `journal.jsonl`, renders each cell (and
  optional repeats) and writes `probe.wav`, `measurement.json` and `fx-state.tsv` (every plug-in parameter of every track
  right before the render, hashed into the receipt as `session_fx_sha256`; a render without it is unavailable); it
  never saves the template. Builds and tests never
  need REAPER.
- **FR-004**: The measurement window runs from the attack to attack + max(gate, 0.4 s) (owner decision 138, option A,
  "Include the ringing tail"; rule version 2; version 1 used min(gate, 3 s)); the measurement gives the sample peak, the
  pre-roll peak, full-scale sample count and EBU R128 momentary loudness (400 ms block, one frame every 100 ms; a 0.4 s
  window has 4 frames). The pre-roll must be measured for at least 0.3 s (block minus hop) and be silent, so no frame
  counts sound from before the attack, such as a neighbour's tail (Codex review).
- **FR-005**: Verdict: `pass` only when peak > -60 dBFS, max momentary >= -55 LUFS and at least 3 frames > -60 LUFS,
  with no full-scale samples; `unavailable` for every case under Edge Cases; `fail` otherwise. Each reason is listed.
- **FR-006**: The rule values are the decision 110 defaults and change only through a rule file; every receipt records
  the rule used.
- **FR-007**: `studio audibility receipt` writes one receipt per distinct result at `receipts/<first 16 hex digits of the cell id>/<sha256
  of the receipt body without created_utc>.json`, never overwriting a file. A receipt holds schema and schema_version 1, the
  cell, the setup identity, the source (`wav` or `recorded`), the WAV sha256, render facts, window, levels, the optional
  repeat noise floor (renders, peak spread, loudness spread), the rule, the verdict, reasons and scope. Readers ignore
  unknown fields, so later checks can add fields under a new schema version.
- **FR-008**: `studio audibility check CANDIDATE --parent --setup --receipts [--cells]` reports every new low velocity,
  accepts only passing `wav` receipts of the exact cell with no contrary receipt, names a receipt on a different
  template, and optionally writes the cell list. With `--keys` (owner decision 140) it answers per key cell (title,
  track, written key, velocity) with its stated context (mix sha, trigger shift, CC7/CC11 at the attack, optional gate
  ticks within +-1 tick per owner decision 141,
  keyswitch); a receipt proves a key cell only in exactly that context and only when it pins the probe binary sha, rule
  version, kit sha, REAPER version and mix sha (Codex review: a key receipt never establishes another gate, shift, CC
  state, articulation or mix).
- **FR-010**: `studio audibility probe-cells PROBES --cells OUT` lists probe cells of existing notes (title, MIDI, setup,
  track, written key, onset tick, optional length in ticks, target velocities and an optional control velocity), any
  velocity 1..127, each keeping the note's gate and controller context; a wrong length or a missing note is refused.
- **FR-009**: The analysis is Qt-free and offline. The commands are CLI-only: they read and write host files by path,
  and the MCP server exposes no file-system tools (parity map: cli_only).

### Key Entities

- **Cell** (`mg.audibility.cell/1`), **cell list** (`mg.audibility.cells/1`), **setup** (`mg.audibility.setup/1`),
  **permit** (`mg.audibility.permit/1`), **plan** (`mg.audibility.plan/1`), **measurement**
  (`mg.audibility.measurement/1`), **rule** (`mg.audibility.rule/1`), **receipt** (`mg.audibility.receipt/1`); fields in
  contracts/audibility.md.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The check refuses 100% of new low velocities without a passing receipt on the same template
  (cli.audibility, analysis.audibility_new_lows).
- **SC-002**: No cell whose window ends before its CC11 plateau, or whose render is silent or too short, is ever
  `pass` (analysis.audibility_plateau_after_window, analysis.audibility_recorded_floor).
- **SC-003**: The organ plateau case gives pass, fail, fail and zero unavailable (analysis.audibility_organ_plateau).
- **SC-004**: Rerunning a receipt changes zero bytes apart from `created_utc` (cli.audibility,
  analysis.audibility_receipt_stable).
- **SC-005**: The four calibration floor readings reproduce `unavailable`, checked locally against the private files and
  reported, never committed.

## Assumptions

- Mix and kit identities are the sha256 of `<file>\t<sha256>\n` lines of the present files (mix: gain.tsv, lowcut.tsv,
  fxset.tsv, delay.txt; kit: fx-funk2.tsv, kset.tsv, levels.tsv), in name order.
- Pre-roll limit -60 dBFS and the 100 ms frame hop are rule parameters with these defaults until the PM rules otherwise.
- The minting of operator permits stays an operator act; agents never mint one.
