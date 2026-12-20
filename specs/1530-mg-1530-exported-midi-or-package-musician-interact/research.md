# Research: MG-1530

- Decision: the mode is a post-pass on the finished lead notes, not an engine parameter. Rationale: it must hold for every
  lead engine and survive humanization; a post-pass is the MG-1543/MG-2073 pattern. Alternative: per-engine phrase endings
  (rejected: dozens of engines, no single guarantee).
- Decision: hold the note to the section end, else drop it and retry. Rationale: keeps pitches of all other notes, never
  overlaps the next section's notes. Alternative: move the note earlier (rejected: changes rhythm of the phrase).
- Decision: AC-2 needs no product change. The MG-524 assistant plans without writing and refuses a run whose target
  changed (`export.target_changed`); the test proves both halves on disk.
- Decision: "defaults" are what the MIDI writers fill in: empty track name -> role name (smf.cpp writes
  `roleName`), velocities clamped to 1..127, pitch bends clamped to -8192..8191. "Missing controllers" follow the export
  choices: program changes and CC 0/32 with "No program changes", every controller of a muted track left out, every
  controller in score.musicxml (the score writes none; MG-648 item `controllers`).
- Decision: the loss summary is a stdout line and a status text, not a new JSON field, so export_report.json keeps its
  bytes (FR-008).
