# Data Model: MG-2182

## PartialConfirmation (new, orchestration, in memory only)

| Field | Type | Rule |
|---|---|---|
| previewHash | string | the preview's `previewHash` when the person confirmed (64 hex) |
| selectionKey | string | `selectionKey(preview.selection)` at that moment |

- `selectionKey(AcceptanceSelection)`: `tracks=<ids ascending, unique, comma-separated, or "all">;bars=<from>-<to>;`
  `chords=<0|1>;sections=<0|1>`. Two selections are the same exactly when their keys are equal (track order and
  duplicates do not matter; clarification 1: any other difference voids the confirmation).
- Not stored: the accepted version's decision keeps today's reason (selection text and preview hash).

## Screen measure list (new, analysis, constant)

- Prefixes `originality.`, `screen.`, `reference_guard.`; bare names `max_overlap`, `weighted_overlap`.
- Exact, case-sensitive comparison; anything else is not a screen measure.

## Unchanged

- AcceptanceSelection, SelectivePreview, RegionLock, StagedMerge, SemanticFinding, analysis::Objective,
  LocatedConstraint: no field added or changed. No schema, no stored format, no migration.
