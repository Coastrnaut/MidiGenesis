# Contract: per-section collisions in the register planner (MG-2591)

## Core
`arrange::SectionBreakdown arrange::registerCollisionsBySection(const Composition& c)` — pure, deterministic, Qt-free.

## JSON (`registerPlanJson`, CLI `mgl registers --json`, MCP `mgl.registers`)
Added fields (all pre-existing fields unchanged):
```json
"sectionsBefore": [{"section": "VERSE", "pitchedNotes": 120, "collidingNotes": 14, "rate": 0.1167,
                    "pairs": [{"a": "KEYS", "b": "PAD", "notes": 12}]}],
"outsideSectionsBefore": 0,
"sectionsAfter": [...],
"outsideSectionsAfter": 0
```
MCP output schema: the four properties are optional (`sections*` arrays of at most 16384 items, more than a 262144-character source can declare, so nothing is truncated, `pairs` at most 64).

## Text (`midigenesis mgl registers PLAN`)
Before the summary line, one line per section of the current plan:
`<label>: section VERSE notes=120 colliding=14 rate=0.117 pairs: KEYS/PAD 12, ...` (at most 3 pairs)
and, only when the layout changed, one `section after` line per section of the chosen layout.
