# Implementation Plan: Constrained decoding, validation feedback and repair loops (RP-241 -> RP-336..339)

**Feature Directory**: `specs/rp-241-constrained-decoding-repair` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A research-only record. Each of the 43 rows of `docs/lab/paper/findings/RP-241.tsv` gets one outcome with evidence,
tagged with the child item it now belongs to (RP-336, RP-337, RP-338, RP-339, or `-` for rows the split dropped). The
analysis re-reads recorded RC1 offline results, product files and the manuscript; it runs nothing. The rows are then
distilled into a rules file, and status.md plus the converge report give each child's outcome against its acceptance.

## Technical Context

**Language/Version**: none (documents only: TSV and Markdown)
**Primary Dependencies**: read-only sources: the findings table, `docs/lab/paper/manuscript.md`, product files under
`src/` and `include/` (read only), `docs/mgl/mgl-1.schema.json`, and recorded results in
`C:/GIT/MidiGenesis-out/rc1/offline/E*-r2` (read only)
**Storage**: three outputs: `docs/lab/paper/findings/RP-241-outcomes.tsv` (stays off main),
`docs/lab/paper/rules/RP-241-constrained-decoding-repair.md` (goes to main), `specs/rp-241-.../status.md`
**Testing**: manual checks in quickstart.md (row-key match, outcome vocabulary, counts, rules size); no ctest
**Target Platform**: the research/rp-241 worktree
**Project Type**: research record
**Performance Goals**: not applicable
**Constraints**: holdout never opened (every search prunes "holdout"); steer.md, codex-wave and codex-exchange tables,
docs/lab/owner and `.specify/feature.json` never opened; no builds, tests, product binaries, tokens, paid or network
calls; no ledger edits; no AI attribution
**Scale/Scope**: 43 rows, 4 children

## Constitution Check

- I (native toolchains): not touched; no build. Pass.
- II (offline, deterministic core): no provider call is made. Pass.
- V (evidence-backed delivery): every outcome cites a file:line, blob or recorded result. Pass.
- VI (honest, measurable quality, no unsupported claims): not-estimable results are reported as such; no effect is
  implied where a result has no estimate. Pass.
- VII (provenance, privacy): holdout never read; quotes under 15 words. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/rp-241-constrained-decoding-repair/
├── spec.md
├── plan.md            # this file
├── research.md        # evidence notes (Phase 0)
├── data-model.md      # outcome line, rule, child status (Phase 1)
├── quickstart.md      # validation steps (Phase 1)
├── checklists/
├── tasks.md
└── status.md          # implement output
docs/lab/paper/findings/RP-241-outcomes.tsv          # implement output (off main)
docs/lab/paper/rules/RP-241-constrained-decoding-repair.md   # implement output (to main)
```

### Source Code (repository root)

None. No source file is changed. Product asks, if any, go to engineering as proposals with file:line and an acceptance
test.

**Structure Decision**: documents only, in the three output paths above.

## Phases

- Phase 0 (research.md): evidence per question, done.
- Phase 1 (data-model.md, quickstart.md): the outcome line, rule and child-status shapes and the checks.
- Implement: rows in table order, commit every 25 rows or fewer; then the rules file, status.md.
- Converge: each child's acceptance line against the outcomes.

## Complexity Tracking

No violations.
