# Research: MG-830 MIDI fidelity

No NEEDS CLARIFICATION remained in the Technical Context. Decisions:

## R1 Where markers come from
- Decision: read FF 06 from every track; a marker is song-level whatever track holds it.
- Rationale: the SMF 1.0 specification places markers in the first track of format 1 files, but DAW exports differ;
  reading every track and merging identical duplicates keeps all information and reports the rest.
- Alternatives: track 0 only (would silently drop markers DAWs put elsewhere, the F3-01 failure class).

## R2 Off-bar markers and keys
- Decision: move to the next bar line and warn (`import.marker_misaligned`, `import.key_misaligned`).
- Rationale: sections and key changes are bar-positioned in the score model; the importer already moves an off-bar time
  signature to the next bar (`import.meter_misaligned`), so the same rule keeps behaviour consistent.
- Alternatives: containing bar (would apply a key to notes before it sounded).

## R3 Conflicting keys
- Decision: same tick -> lowest track index wins; same bar from different ticks -> later tick wins; always
  `import.key_conflict` naming both.
- Rationale: the RP-178 audit (F3-02 Fix) asks to keep track 0 and warn; the later tick is the key in force at the bar
  line once an off-bar key has moved.

## R4 One report helper
- Decision: one helper in the export module builds lines and JSON from `SmfExportReport`, reusing the bundle's detail
  text (`keyApproxDetail`) and `SmfExportReport::describe()`.
- Rationale: identical text across paths by construction; the bundle (MG-648) stays byte-for-byte unchanged.
- Alternatives: make the `report` argument of `compositionToSmf` mandatory (audit suggestion): touches 20+ internal
  callers (hash computations, campaigns) with no user-facing output; rejected as out of scope.

## R5 MIDI-producing fixture
- Decision: an original 8-bar MGL plan in A lydian whose pad engine yields exactly one same-pitch overlap at seed 1.
- Rationale: MGL refuses hand-written same-pitch overlaps (`mgl.patch.overlap`), and album export needs a plan; a plan
  feeds mgl compile, album add-track and (via `--project`) midi-export and ws import with the same song.
- Measured (slot build at e106da62): seed 1 -> 1 rewrite (`track 1 'PAD' key 83: note 10 at tick 1920 ends at tick 2879
  instead of 3840 before note 11 at tick 2880`) and 1 key approximation (A lydian).

## R6 MCP schema change
- Decision: `export_report` is a required output property of `export.midi` and `song.export`.
- Rationale: strict tools declare every field; the catalogue hash change is a deliberate re-pin under MG-651
  (`scripts/update_goldens.py --class mcp --reason ...`, trailer `Re-pin-cause: MG-830`).
