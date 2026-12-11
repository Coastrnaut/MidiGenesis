# Implementation Plan: Q9 reference provenance, bounded domain and uniform fallback (RP-197)

**Branch**: `research/paper` (worktree) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-197-q9-reference-provenance-bounded/spec.md`

## Summary

Write three research input files for the Q9 endpoint check of the 400 USD study design, in a new shared folder
`docs/lab/research-review-audit/agents-1210b/q9-q11/`: the Q9 rule (`q9-rule.md`), the Q9 planted cases with expected
values (`q9-cases.md`) and the fallback record template (`q9-fallback-record.md`). The rule consolidates b98 part 4 §1
with design v6.5 §8 (GEN-free R, bounded domain) and b108 §Q9 (provenance list, enumeration, calibration, fallback). The
expected values are computed by hand from the rule. Each file is hashed (sha256) and the hashes go into status.md and a
handoff note to engineering (MG-1145 census; oracle and fixtures). Receipts owed by others (census, Q9R PASS, owner
choice) are tracked as blocked tasks.

## Technical Context

**Language/Version**: Markdown only; no code. Hashes with `sha256sum` (Git Bash coreutils).
**Primary Dependencies**: source texts b98 part 4 §1, b108 §Q9, b85r6 part 5 §5.1, b76 r19-07, design v6.5 §5/§8
(read only).
**Storage**: tracked Markdown under docs/lab/research-review-audit/agents-1210b/q9-q11/ and specs/rp-197-*/.
**Testing**: grep counts (branch coverage, 0 unfilled placeholders, banned wording), sha256 re-hash, hand recomputation
of a sample of expected values in status.md.
**Target Platform**: Windows 11 research worktree.
**Project Type**: research documentation (rule text and expected values).
**Performance Goals**: none.
**Constraints**: outcome-blind; holdout pruned; no builds, tokens, ctest, provider calls or spend; no edits to frozen or
registration-listed files, to design v6.5/v6.6 or to other agents' spec folders; no commit (the research lead commits);
LF line endings.
**Scale/Scope**: about 60 planted cases; 12 rule branches.

## Constitution Check

- I/II/III/IV (toolchain, offline Qt-free core, engines, MIDI correctness): no product change. PASS
- V (test-first, evidence-backed): expected values are written before any oracle run; receipts close only with a
  committed artifact and a non-writer PASS. PASS
- VI (honest claims): Q9 wording forbids "original"/"no copied material"; "0 of 100 bounds the rate below about 3%",
  never "zero". PASS
- VII (provenance, privacy, licence): synthetic references only; nothing sealed, restricted or external read. PASS
- Workflow: full Spec Kit flow; engineering work as a handoff note. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-197-q9-reference-provenance-bounded/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/q9-input-files.md   # required sections of the three research files
├── checklists/requirements.md, checklists/review.md
├── tasks.md
├── handoff-engineering.md         # MG-1145 census and oracle/fixture needs, with file hashes
└── status.md                      # hashes, counts, blocked receipts
```

### Research deliverables

```text
docs/lab/research-review-audit/agents-1210b/q9-q11/
├── q9-rule.md              # RP-197 (this feature)
├── q9-cases.md             # RP-197
├── q9-fallback-record.md   # RP-197 (template, unfilled branch)
├── q10-...                 # RP-198
└── q11-...                 # RP-199
```

**Structure Decision**: one shared folder for the three Q features so engineering reads its input files in one place;
one file per artifact so each can be hashed on its own.

## Complexity Tracking

None.
