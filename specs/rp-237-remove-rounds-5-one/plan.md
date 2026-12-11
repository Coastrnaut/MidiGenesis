# Implementation Plan: Remove rounds 5: one labelled history area (RP-237)

**Feature directory**: `specs/rp-237-remove-rounds-5-one` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Read RP-189's inventory (records), registration list and RP-233's allow-list; count each record's full-path readers
in every tracked text file; decide a verdict per record; write `move-table.tsv`, `history-readme-draft.md` and
`README.md` (method, counts, move procedure, blockers) under `docs/lab/research-review-audit/rp-237/`. Nothing moves.

## Technical Context

**Language**: Markdown and TSV outputs; one throwaway read-only scan script in the scratch folder, run with `python -I`,
not committed. **Inputs (read only)**: `rp-189/inventory.tsv`, `rp-189/registration-paths.txt`, `rp-233/allow-list.tsv`,
tracked text files (holdout paths, the run-rulings file and cells files skipped). **Testing**: quickstart.md checks.
**Constraints**: no build, token, ctest or money; no move, rename, edit, delete or commit. **Scale**: 539 records.

## Constitution Check

- Research does not implement product changes: pass. Frozen records and registration paths untouched: pass (O-18:15).
- Gated specs never edited: pass (spec-cited records stay). Plain English, no regex: pass.

## Project Structure

```text
specs/rp-237-remove-rounds-5-one/        spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-237/   README.md, move-table.tsv, history-readme-draft.md (new)
```

## Phases

Phase 0 research.md (D1-D4); Phase 1 data-model.md, quickstart.md; no contracts. Post-design check unchanged: pass.
