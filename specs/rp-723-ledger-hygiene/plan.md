# Implementation Plan: Research ledger and records hygiene (RP-723, RP-591, RP-388, RP-485, RP-385)

**Branch**: `research/clean-a` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Write three research documents and one status file. `docs/lab/paper/rules/RP-723-ledger-schema.md` describes the research ledger
as it is, the proposed next version and the read-only checks (RP-723, RP-591). `docs/lab/paper/rules/RP-388-register-conventions.md`
fixes the conventions for sources, screening, contrary and red-team records (RP-388, RP-591, RP-385). A rules file
`docs/lab/paper/rules/RP-485-record-correction.md` holds the correction practice and a "Dated corrections" section
(RP-485). `specs/rp-723-ledger-hygiene/status.md` maps all 32 findings, proposes a status per item, lists engineering
asks, proposed ledger text fixes and owner questions.

## Technical Context

**Language/Version**: none (Markdown only)
**Primary Dependencies**: none
**Storage**: files under `docs/lab/paper/` and this spec folder
**Testing**: reading checks in quickstart.md; `git diff --name-only` against the starting commit for forbidden paths
**Target Platform**: repository documents
**Project Type**: research documentation
**Performance Goals**: not applicable
**Constraints**: no ledger.json edit; no frozen, registered or tool files; no holdout paths; plain English
**Scale/Scope**: 5 items, 32 findings, 3 new documents, 1 status file

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | No build, no tool change | Pass |
| II Offline, deterministic core | No code, no network | Pass |
| V Test-first, evidence-backed | Each finding maps to a named file section; reading checks in quickstart | Pass |
| VI Honest claims | Items with unmet acceptance stay pending; owner decision stated as open | Pass |
| VII Provenance | Corrections are dated notes beside records; registered bytes unchanged | Pass |

No violations. Re-checked after design: unchanged.

## Inputs (read at 130dbf97c)

- `docs/lab/paper/ledger.json` items RP-723, RP-591, RP-388, RP-485, RP-385 and the split source dictionary.
- `docs/lab/idea-inventory/owner-packet/decide.md` card 5 (RP-723).
- `docs/lab/research-review-audit/agents-1210b/b16-research-ledger-speckit-design.md` (ledger options, nine checklist
  items, check list), `b29-13r3-research-response.md` (D-10), `b70-r4-research-input.md` section 8.
- The finding locators of each item (sources.csv, redteam-register files, screening.csv, the literature review JSON
  files, the closeout tracker, rev04 X8 disclosure, the doc-cut packet).

## Spot-check sample for RP-485 (fixed before the check)

1. Ledger item RP-164 (done): evidence names a scratchpad verification report. Expected to break rule "keep
   verification reports in the repository".
2. Ledger item RP-094 (done): title "Evidence C15-R1: same". Expected to break "done records read as done, full titles".
3. Ledger item RP-251 (superseded parent, done children): expected to pass.
4. `docs/lab/paper/v2/reproduction-rules.md` line 75 (registered): expected to pass once the dated correction exists
   outside the file and the file is unchanged.
5. `docs/lab/research-review-audit/rev04-x8-disclosure.md` (closeout record of raw-only counts): expected to pass the
   rule on counts quoted from lost raw runs.

## Project Structure

```text
specs/rp-723-ledger-hygiene/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/documents.md
└── checklists/requirements.md, checklists/records.md

docs/lab/paper/
├── rules/RP-723-ledger-schema.md        (new; RP-723, RP-591)
├── rules/RP-388-register-conventions.md (new; RP-388, RP-591, RP-385)
└── rules/RP-485-record-correction.md     (new; RP-485)
```

**Structure Decision**: two plain documents beside the ledger and registers they describe, one rules file in the
existing rules folder, everything else in the spec folder.

## Complexity Tracking

None.
