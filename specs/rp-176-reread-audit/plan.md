# Implementation Plan: Full re-read audit of every counted evidence link (RP-176)

**Branch**: `research/paper` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-176-reread-audit/spec.md`

## Summary

The lead pins the evidence register and builds `docs/lab/paper/archive/reread-audit/manifest.json` (per claim, every counted link
with its cached PDF path and expected sha256; a `_pin` object records the commit and register digest). Twenty reader
agents run in parallel, one per claim C01..C20. Each reader re-verifies every cached file's sha256, extracts its text
(`pdftotext -layout`, page by page; page images only when no text layer exists), reads each counted link of its claim
against the link record at the pin in `docs/lab/paper/evidence/literature/CXX.json`, checks identity, locator, every number and
quotation, entailment, directness, music domain, every manuscript sentence citing the work and its reference-list
entry, and writes only `docs/lab/paper/archive/reread-audit/reread-CXX.json` (contract: [contracts/reread-file.md](contracts/reread-file.md)).
A small standard-library script `docs/lab/paper/tools/reread_audit.py` gives readers the manuscript lines that match a
work's citation (`cites`), validates the 20 files against the contract and the register (`check`) and prints the count
tables for the summary (`counts`). The lead then applies fixes in `lit/CXX.json` and `manuscript.md` with wording-log
entries, has independent reviewers write `lit/review-round14-CXX.json` for every defect that changes a counted
verdict, regenerates the registers with `integrate.py` and `build_sources.py --offline`, and writes
`docs/lab/paper/archive/reread-audit/reread-summary.md`.

## Technical Context

**Language/Version**: Python 3 run as `python -I` (standard library only) for `reread_audit.py`; readers use the
`pdftotext` binary already on the machine (`/mingw64/bin/pdftotext`, Git for Windows) and Python `hashlib`
**Primary Dependencies**: none beyond the standard library and `pdftotext`
**Storage**: JSON files under `docs/lab/paper/archive/reread-audit/`; Markdown summary
**Testing**: `reread_audit.py check` (schema, coverage, hash equality, citation-line coverage, verdict consistency);
`integrate.py` and `build_sources.py --offline` regenerate without error; register counted total equals the summary
**Target Platform**: Windows 11 developer machine, offline
**Project Type**: research audit (documents and one validation script; no product code)
**Performance Goals**: 20 readers in parallel; each claim (15-29 links) read in one agent session
**Constraints**: cached PDFs only, no downloads except an open-access re-fetch after a hash failure, no provider calls,
no spending, no scholarly-index queries; readers write only their own audit file; the lead serialises edits to
`lit/`, the manuscript and the registers; no commits by readers
**Scale/Scope**: 373 counted links over 299 works, 20 claims, one 2,295-line manuscript

## Constitution Check

- I Native Windows toolchain: no build change; PASS.
- II Local-first, offline, deterministic core: offline; cached files only; no product change; PASS.
- III Modular engines and safe optional integrations: no integration touched; PASS.
- IV Verified MIDI correctness: not applicable (no MIDI output); PASS.
- V Test-first, evidence-backed delivery: every verdict cites a page of a hash-verified file; coverage is checked by
  a script; PASS.
- VI Honest, measurable quality and no unsupported claims: the feature exists to remove unsupported wording; counting
  stays with the review rule (`countable()`), never a manual edit; PASS.
- VII Provenance, privacy and license preservation: sha256 per file; no copied text beyond short locator quotations in
  audit records; no credentials read; PASS.
- Research boundary (CLAUDE.md research section): no src/, CMake, presets, tests, scripts/ or MG IDs; PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-176-reread-audit/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── manifest.md
│   ├── reread-file.md
│   └── reread-audit-cli.md
├── checklists/
├── tasks.md
└── status.md
```

### Source Code (repository root)

```text
docs/lab/paper/archive/reread-audit/manifest.json           # lead (exists; _pin added)
docs/lab/paper/archive/reread-audit/reread-C01.json .. C20  # one per reader
docs/lab/paper/archive/reread-audit/reread-summary.md       # lead
docs/lab/paper/tools/reread_audit.py         # new: cites / check / counts
docs/lab/paper/evidence/literature/CXX.json                  # lead fixes + wording_log
docs/lab/paper/evidence/literature/review-round14-CXX.json   # independent reviewers, only where a counted verdict changes
docs/lab/paper/manuscript.md                 # lead fixes
docs/lab/paper/evidence-register.json, sources.json, sources.csv and the other integrate.py outputs  # regenerated
```

**Structure Decision**: all outputs live in the paper research area; readers and reviewers each own one file; the lead
owns every shared file.

## Agent roles

| Role | Count | Writes | Reads |
|---|---|---|---|
| Lead | 1 | manifest `_pin`, lit/CXX.json, manuscript.md, registers, summary | everything |
| Claim reader | 20 (C01..C20, parallel) | `audit/reread-CXX.json` only | manifest, lit/CXX.json at pin, cached PDFs, manuscript |
| Round-14 reviewer | 0..20 (one per claim with a counted-verdict change) | `lit/review-round14-CXX.json` only | the reread file, lit/CXX.json, cached PDFs |

A reviewer for claim CXX is never the agent that read CXX. Reader briefs name the feature (RP-176), the claim, the
manifest path, the contract, the verdict rules (spec FR-004..FR-008 and Clarifications) and the write boundary.

## Complexity Tracking

None.
