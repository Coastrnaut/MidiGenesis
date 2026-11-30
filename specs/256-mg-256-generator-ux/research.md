# Research: MG-256 Generator UX

## Decision 1: Preview and apply share one computation (MG-254 one-stage pipeline)

- **Decision**: A preview is `runPipeline` on a single `generate` stage; Apply runs `applyPipeline` on that result inside `StudioDocument::apply`.
- **Rationale**: Preview and applied notes are identical by construction; locks, transactions and typed errors come from one tested path.
- **Alternatives**: `edit::regenerateRegion` (takes no parameters, different seed stream), a new apply routine (duplicated lock logic).

## Decision 2: Query semantics

- **Decision**: Case-insensitive AND over whitespace-separated words across id, name, category, description and provenance; filters combine with AND; id order.
- **Rationale**: Predictable, identical in GUI and CLI, cheap enough for 292 entries on each keystroke.

## Decision 3: Comparison with the existing MG-276 difference model

- **Decision**: Symbolic metrics of each candidate as a single-track composition; `candidateDifferences` + `CandidateDiffModel`.
- **Rationale**: Reuses tested, honest presentation (values and deltas only).

## Decision 4: Accessibility rules

- **Decision**: Explicit `setAccessibleName` on every interactive widget (including table corner buttons via the existing helper pattern), explicit Alt+key panel shortcuts on action buttons (shown in labels and accessible descriptions; mnemonics were tried first and do not fire under the offscreen platform plugin, and mixing both would make the keys ambiguous), Ctrl+F, Enter-to-preview; tested by walking children and driving the flow with key events.
- **Rationale**: Qt 6.8 CI rule followed by existing panels (MG-162, MG-276 tests).

## Sources

None needed: `feature_map` records MG-256 with the rationale "generator UX exposes the project's registry in GUI/CLI".
