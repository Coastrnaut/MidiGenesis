# Feature specification: MG-3619 (F12) protected source identity

**Feature branch**: `feat/mg-3607-identity-check` (group branch) · **Created**: 2026-12-16 · **Status**: draft
**Input**: MGCHART-TAKEOVER.md section F12 (steer/codex), owner rulings 128 and 130-134.

## User scenarios

### Story 1 (P1): a protected write refuses anything it was not authorised to change
A tool asks the chart writer to replace one lane take in one section of a parent chart. It sends a protection record
naming the parent digest, the section, the lane, the authorised spans, the original notes it means to change (by
index) and protected events in any lane. If anything changed between validation and write, or the edit reaches beyond
what was authorised, the writer refuses with one precise reason code and writes nothing.

**Acceptance**
1. Given a protection record whose parent digest no longer matches the source bytes, when the write runs, then it
   refuses `chart.write.stale`.
2. Given a protection record edited after it was hashed, then it refuses `chart.write.protection_changed`.
3. Given an original index whose recorded note is no longer in the parent at that index, then `chart.write.stale_index`.
4. Given a protected event absent from the parent, then `chart.write.stale_protected`; present in the parent but
   changed or missing in the candidate (also in an adjacent lane), then `chart.write.protected`.
5. Given an edit (a removed or added note) outside every authorised span (a return outside the declared occurrence),
   then `chart.write.unauthorised`.
6. Given two authorised spans that overlap, or a protected event of the target lane inside an authorised span, then
   `chart.write.ambiguous`.
7. Given a same-count edit that removes one attack and duplicates another (rule 8C), then `chart.write.substitution`.
8. Given section or lane in the record that differ from the request, then `chart.write.scope`.

### Story 2 (P2): every promoted write carries its own receipt
A successful protected write returns a receipt: parent source digest, candidate source digest, candidate MIDI digest,
protection digest, section, lane and branch name. Two parents that differ only in comments or blank lines get distinct
receipts even when their MIDI is identical, so each branch keeps its provenance.

## Requirements

- FR-1. Write requests accept an optional `protection` object with: `parent_sha256` (required, equal to the request's
  source digest), `section`, `lane` (required, equal to the request's), `spans` (list of section-relative
  `{start, end}` tick spans, half-open, at least one), `indices` (optional list of `{index, note}`: the 1-based
  position of an original note of the target lane in the section, in start order, and its note record), `protected`
  (optional list of `{lane, note}` with section-relative note records), `branch` (optional text) and `sha256`
  (required): the SHA-256 of the canonical JSON of the object without `sha256`.
- FR-2. Checks run before any output, in this order, each with its own reason code: record shape
  (`chart.write.protection`), digest (`chart.write.protection_changed`), parent digest (`chart.write.stale`), section
  and lane (`chart.write.scope`), ambiguous spans (`chart.write.ambiguous`), stale indices and protected events
  (`chart.write.stale_index`, `chart.write.stale_protected`), then after the candidate is built: edits outside the
  spans (`chart.write.unauthorised`), substitution (`chart.write.substitution`) and protected events in the candidate
  (`chart.write.protected`). Messages name the lane, the section-relative tick and the note.
- FR-3. An edit is a note present on one side only (the existing removed/added lists); it is authorised when its start
  and end lie inside one span. Pitch, velocity, timing and length edits inside spans stay allowed (ruling 128).
- FR-4. Substitution (8C): the edit keeps the note count of the target section but some (start, duration) slot gains
  a copy while another slot loses one.
- FR-5. Every successful write with a protection object returns `receipt`: `parent_sha256`, `source_sha256`,
  `midi_sha256`, `protection_sha256`, `section`, `lane`, `branch`. Writes without `protection` behave as before.
- FR-6. Comment-only and blank-line differences in the parent are allowed bytes (rulings 130, 132): they change the
  parent digest and so the receipt, never the verdict of the checks above.

## Success criteria

- SC-1. Each refusal of Story 1 is reproduced by a synthetic test with its exact reason code and no output.
- SC-2. An authorised edit inside a span passes and returns a receipt; repeating it gives the same bytes.
- SC-3. Two parents differing only by a comment line give the same MIDI digest and different receipts.

## Assumptions

- Spans are section-relative ticks like the request's notes; protected notes use the same record shape as notes.
- The protection record is checked by the core writer only; CLI and MCP pass it through unchanged (MCP schema parity
  is F25's).
- Dependencies F03 and F09 (fault pack, contracts) are not merged; this builds against the MGCHART-TAKEOVER contract
  (divergence note).
