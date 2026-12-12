# Research: AI provenance mark

## R1 SMF carrier
- Decision: text event (meta 0x01) at tick 0 on track 0.
- Rationale: universally preserved by readers and DAWs; does not replace a copyright notice (0x02) the person may set.
- Alternatives: copyright 0x02 (collides with the person's notice); sequencer-specific 0x7F (opaque to people).

## R2 MusicXML carrier
- Decision: `identification/miscellaneous/miscellaneous-field name="midigenesis-ai-provenance"`.
- Rationale: MusicXML 4.0's place for application metadata; schema-valid after `encoding`.

## R3 What counts as model-written
- Decision: a version authored by an agent role, or any version that records a provider (an approved proposal), in the
  exported revision's ancestry (first and merge parents).
- Rationale: approvals bring a model's proposal onto main under the person's name; ignoring them would miss the common
  path. Ancestry, not the current notes, decides because the stored records say who wrote versions, not which notes
  survived.
- Alternatives: only the head version's author (misses earlier AI versions); per-note provenance (not stored).

## R4 Where the setting lives
- Decision: `studio export --ai-provenance` (CLI used by people, agents and MCP hosts); core option shared so the window
  can adopt it later.
