# Implementation Plan: Live engineering docs in backlog words

**Branch**: `specs/r8-1187-1196` (spec folder `specs/1194-mg-1194-live-engineering-docs-in-backlog-words`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1194-mg-1194-live-engineering-docs-in-backlog-words/spec.md`

## Summary

Classify every round line in the area into reword or keep (research R1), reword living prose by the replacement order
of the clarifications (R2), keep quotes, dated entries, allocation entries, paths and names, prove untouched files by
blob hash and the ledger by an unchanged `mg_ledger validate` output, run the link check, list kept lines and lower
the ratchet.

## Technical Context

**Language/Version**: Markdown only (no code, no generated page edited by hand)

**Primary Dependencies**: MG-1184/MG-1185 (inventory, check, ratchet), MG-1053 (link check `docs.links`)

**Storage**: none besides `evidence/` and the history-words ratchet

**Testing**: `^(governance|docs)\.` through the test token (includes `docs.links` and `governance.no_round_wording`); `mcp.tool_catalog_current`; before/after `mg_ledger validate`

**Target Platform**: N/A (docs)

**Project Type**: documentation

**Performance Goals**: N/A

**Constraints**: plain English; CLAUDE.md untouched; dated, generated and data files untouched

**Scale/Scope**: 17 area files, about 140 lines with a round word (excluding the untouched records)

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| V Test-first evidence | PASS | before captures and blob hashes recorded first |
| VI Honest quality | PASS | quotes and dated records keep their text |
| VII Provenance | PASS | records untouched; links proven |

## Project Structure

```text
specs/1194-mg-1194-live-engineering-docs-in-backlog-words/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/wording-rules.md
├── evidence/ (written at implement)
└── tasks.md

README.md, docs/cli/README.md, docs/mgl/README.md, docs/mgl/grammar/versioning.md, docs/guides/engines.md
docs/lab/engineering/{README.md, backlog.md, steer.md}
docs/lab/engineering/backlog/{README.md, plan.md (introduction only), backlog.md, claude-md-proposal.md}
docs/lab/engineering/process/*.md, docs/lab/engineering/security/*.md
docs/lab/engineering/release/{packaging.md, release-readiness.md, release-readiness-gate.md, offline-regression.md}
```

**Structure Decision**: in-place edits; no file moves (MG-1195 moves records).

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/wording-rules.md](contracts/wording-rules.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
