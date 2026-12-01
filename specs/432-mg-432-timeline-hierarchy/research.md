# Research: MG-432 Timeline hierarchy

Sources registered: S510, S511 (docs/research/sources.json). Notes: docs/round3/research/timeline-hierarchy.md.

## Decision 1: Derived read model rebuilt per snapshot

- **Decision**: `Timeline::build(const Composition&)` returns an immutable value; the UI rebuilds after each change.
- **Rationale**: Round 3 forbids competing mutable scores (autocreator sections 4 and 5). A rebuild cannot drift; an
  incremental model would need its own invariants and could diverge.
- **Alternatives**: incremental updates from edit commands (rejected: second authority, harder to prove); storing
  arrangement objects in the score (rejected: schema change, duplicates note ownership).

## Decision 2: Clips are derived (track x region)

- **Decision**: a clip is the set of a track's notes whose start lies in one region (section or gap).
- **Rationale**: the canonical score stores continuous note lists per track. S510 (Ableton Arrangement View 6.1)
  shows clips in per-track lanes; the equivalent here is a per-section grouping so lanes read as an arrangement
  without inventing stored clip objects.
- **Alternatives**: clips from note gaps (silence detection) - unstable under small edits, no musical meaning;
  one clip per track - loses structure.

## Decision 3: Region partition with earliest-section ownership

- **Decision**: sort sections by (begin tick, index); regions cover [0, bar-rounded end) without overlap; the earlier
  section owns overlapping material; gaps become "unsectioned" regions.
- **Rationale**: every note in exactly one clip (FR-003) while still showing every section entry.
- **Alternatives**: refuse overlapping sections (rejected: hides a loadable song).

## Decision 4: Plan status from the stored MGL plan

- **Decision**: use `orch::wb::planState`; compare plan sections (name, bars) with score sections (label, bars) by
  index; statuses none/matched/detached/unloadable.
- **Rationale**: Round 3 requires explicit plan detachment, never silent recompilation (section 5).

## Decision 5: Fingerprint

- **Decision**: SHA-256 of canonical `toJson(song).dump()` (same serialization as the workbench "noplan" fingerprint).
- **Rationale**: covers notes, sections, locks, mute/solo and the stored plan text; cheap relative to rendering.
- **Alternatives**: MG-320 revision envelope - not yet wired to the studio document; adopt when the workspace
  service publishes revisions (the read model then keys on the revision ID).

## Decision 6: Overview+detail framing

- **Decision**: the hierarchy is the "overview" data for an overview+detail layout (timeline above the piano roll).
- **Rationale**: S511 (Cockburn, Karlson, Bederson 2009) classifies overview+detail (spatial separation) versus
  zooming (temporal separation) and focus+context; MG-436 adds zoom and minimap on top of this model.
- **Limits**: a survey classification, not evidence that this specific layout is usable.
