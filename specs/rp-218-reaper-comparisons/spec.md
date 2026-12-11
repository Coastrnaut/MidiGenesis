# Feature Specification: REAPER comparisons (RP-218)

**Feature Directory**: `specs/rp-218-reaper-comparisons`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-218 (P3; bound 2026-12-10 from `C:/GIT/MidiGenesis-tmp/alloc-research.md`, owner 18:05 EST
"Draft and bind tonight"). steer.md 844e3741f §8 "Research order after T6 ($0)" item 9 "REAPER comparisons" and §3
"No manual DAW steps: REAPER work is automated only". Origin rows: N2', IDEA-08, IDEA-09, IDEA-11
(`docs/lab/research-review-audit/steer12-6-research-input.md` §1 row 48 and §5 item 10; steer.md 93335f23b rows 8, 45,
46, 48). Acceptance: "Comparison list committed (sha) before the run; comparisons from automated receipts only; 0 manual
steps; 0 USD".

## Context

MidiGenesis exports standard MIDI files. A digital audio workstation (REAPER) can open them, and an automated script can
read back what the host made of them (tempo map, events, takes) and write it out again. Comparing the exported file with
the host's automated readback shows whether the host reads the file as MidiGenesis meant it. Engineering builds the
automated host sandbox and its writer receipt (MG-1156, B11) and the host stages (MG-1090; take lanes MG-1157; stems
MG-1158). Until that sandbox exists no host claim is made, and a writer fallback (MidiGenesis writing the file itself)
is labelled `export_not_host`, never a host result.

This feature fixes the comparison list, the fixture list and the decision rules now, outcome blind, and runs the
comparisons later from automated receipts only. REAPER install and any licence purchase are owner decisions (steer §10);
this feature buys nothing and installs nothing.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: What tolerance applies to note events and the tempo map? → A: Note events (pitch, channel, onset tick, duration
  tick, velocity) exact after rescaling to the export's ticks per quarter note; tempo map compared as seconds at every
  bar line, within 1 ms; time signatures exact.
- Q: How many synthetic fixtures, and who makes the files? → A: 12 fixtures F01-F12 defined in the protocol by event
  class; the files are made at run time by the MG-1156 fixture step or as research MGL test songs, and their hashes are
  written into the report before the first comparison.
- Q: Where does the report live? → A: In the same protocol file, as a "Report" section with empty slots now.
- Q: What causes may a mismatch carry? → A: A closed list: host rounding, host import setting, export defect, receipt
  defect, unknown. "unknown" is allowed but counted and named.
- Q: Which MIDI-lane derivatives are used? → A: None unless the lead sends a named, hashed list after the MIDI lane
  closes; each derivative keeps its build (frozen / optimised) and T2 cell and is reported in its own table.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Comparison list fixed before any run (Priority: P1)

**Why this priority**: the acceptance needs the list committed (sha) before the run; it must be written blind.

**Independent Test**: The protocol file lists every comparison with its id, inputs, compared fields, tolerance, outcome
labels and the receipt fields it reads; it lists the fixtures with ids and event classes; it holds no run value.

**Acceptance Scenarios**:

1. **Given** the origin rows (N2', IDEA-08/09/11), **When** the list is written, **Then** each origin row maps to at
   least one comparison id, and each comparison names its origin row.
2. **Given** the list, **Then** every comparison has a tolerance (exact, or a stated number and unit) and the outcome
   labels `match`, `mismatch (cause)`, `export_not_host` and `not_run (reason)`.
3. **Given** the protocol file, **Then** it contains no number from any run.

### User Story 2 - Run the comparisons from automated receipts (Priority: P2)

**Why this priority**: the run itself needs T6, MG-1156, MG-1090 and the owner's REAPER decision, so it comes later.

**Independent Test**: For each comparison and fixture, the report row cites a receipt (host build, script hash, input
and output hashes) and gives exactly one outcome label; the report states the list's commit sha, 0 manual steps and
0 USD.

**Acceptance Scenarios**:

1. **Given** a sandbox receipt for a fixture, **When** a comparison runs, **Then** its outcome comes only from that
   receipt's output files.
2. **Given** a step that would need a person to click, type or listen, **Then** that comparison is `not_run (manual
   step needed)`; it is never done by hand.
3. **Given** no sandbox receipt (writer fallback only), **Then** the row is `export_not_host`, and no sentence calls it
   a host result.

### Edge Cases

- REAPER not installed or no licence decision: every row `not_run (owner REAPER decision pending)`; nothing bought.
- A receipt lacks the host build or script hash: the row is `not_run (receipt incomplete)`.
- The host rounds tempo or ticks: judged only against the pre-stated tolerance; a tolerance is never changed after a
  run value is seen.
- MIDI-lane derivatives: used only after the MIDI lane closes and the lead authorizes them, kept per build (frozen vs
  optimised) and never pooled with synthetic fixtures.
- Ableton Live: no comparison here; no sentence says "tested in Live".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The protocol MUST be in `docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md`, with the
  comparison list, fixture list, tolerances, outcome labels, receipt fields and report shell.
- **FR-002**: Each comparison MUST name its origin row (N2', IDEA-08, IDEA-09 or IDEA-11), compared fields, tolerance
  and the engineering feature whose receipt it reads (MG-1156, MG-1157, MG-1158, MG-1090).
- **FR-003**: The list MUST be committed by the research lead and its sha recorded in the report header before the
  first comparison runs; an edit after that needs a new dated version and sha, and rows already run stay under the old
  version.
- **FR-004**: Outcomes MUST come from automated receipts only; 0 manual DAW steps.
- **FR-005**: The writer fallback MUST be labelled `export_not_host` and never counted as a host result.
- **FR-006**: The feature MUST spend 0 USD, buy nothing and install nothing; REAPER install and licence stay with the
  owner.
- **FR-007**: Synthetic fixtures MUST come first; MIDI-lane derivatives only after the lane closes and with the lead's
  authorization, stratified by build and never pooled.
- **FR-008**: Outcome blind until the run: no run folder, cells file, lane-log result field or rulings file is read;
  the holdout is pruned and never opened.
- **FR-009**: Claims are limited to "the automated host readback matched / did not match the export under rule X"; no
  claim about musical quality, other hosts or Ableton Live.
- **FR-011**: Tolerances MUST be: note events exact (after ticks-per-quarter rescaling), bar-line seconds within 1 ms,
  time signatures exact; a `mismatch` MUST carry one cause from the closed list (host rounding, host import setting,
  export defect, receipt defect, unknown).
- **FR-012**: The protocol MUST define 12 synthetic fixtures F01-F12 by event class; their file hashes are written into
  the report before the first comparison.
- **FR-013**: Each run row MUST record the host build from its receipt; rows from different host builds are reported
  in separate tables and never pooled.
- **FR-010**: Asks to engineering and the owner MUST go to `specs/rp-218-reaper-comparisons/handoff.md`.

### Key Entities

- **Comparison**: id, origin row, inputs, compared fields, tolerance, receipt source, outcome label.
- **Fixture**: id, event class, origin (synthetic / MIDI-lane derivative with build), definition, hash (at run).
- **Receipt**: host build, script hash, input hash, output hashes, time EST (from MG-1156).

## Success Criteria *(mandatory)*

- **SC-001**: 100% of origin rows (4) map to at least one comparison; 100% of comparisons have a tolerance and labels.
- **SC-002**: The list's commit sha is recorded before the first run row (0 rows dated before it).
- **SC-003**: Each run row has exactly one outcome label and a receipt citation (100%).
- **SC-004**: 0 manual steps, 0 USD and 0 host claims without a sandbox receipt in the report.

## Assumptions

- MG-1156 gives a receipt with host build, script hash and input/output hashes; MG-1090 gives the REAPER stage.
- The owner's REAPER install and licence decision comes before any run; until then rows are not_run.
- The lead (Windows operator) runs the scripted host steps and sends receipts; research does the comparisons from the
  receipt files only.
- Times EST. The run is exploratory and $0.
