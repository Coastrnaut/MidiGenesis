# Implementation Plan: Document cut after X06, the deletion wave (RP-194)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now, outcome blind and before any predecessor is met: one research file,
`docs/lab/research-review-audit/after-t6/rp194-document-cut.md`, holding the fixed deletion protocol (definitions, the
five deletion conditions, protected classes, counting rule, approval record format, wave checks) and an empty deletion
list and Waves part. After RP-189, RP-223 waves and X06, and with per-path owner approval, the research lead runs the
waves: each wave appends a dated record to the Waves part and deletes the approved files in one scoped commit. Nothing
is deleted by this feature's agents.

## Technical Context

**Language/Version**: none (Markdown); checks by `git ls-files`, `git grep -F` (fixed-string) and counting
**Primary Dependencies**: RP-189 inventory and map (`docs/lab/research-review-audit/rp-189/`, read only, in progress by
another agent); RP-223 wave records (not yet written); doc-cut-decision-packet.md §0 and §2 (owner rule list, counting
rule); engineering B16 (MG-1126, PARKED) and MG-1099
**Storage**: one research file under `docs/lab/research-review-audit/after-t6/` (the folder of the post-T6 research
items; X06 comes after T6)
**Testing**: quickstart checks in words and fixed-string searches; governance/docs ctest after each wave by the
research lead through the build token
**Target Platform**: repository documents only
**Project Type**: research protocol and record shell (doc-only)
**Performance Goals**: none
**Constraints**: no deletion now; no file moved or renamed; holdout never listed or searched; no build, binary, token,
ctest or money now; no commit (the research lead commits); no edit to frozen, registered, engineering or lead-owned
files; plain English, no regex patterns
**Scale/Scope**: research count from about 1,000 tracked research files to ≤ 19; total to < 40

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build or binary. Pass |
| III | No provider call; 0 USD. Pass |
| V | Protocol fixed and committed before any deletion; every path gets a row and a reason. Pass |
| VII | Frozen and registered records untouched; history kept in git by commit sha. Pass |
| Workflow | Research changes no product code, tests, CMake or scripts; engineering readers go to engineering. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-194-document-cut-after-x06/              spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/after-t6/rp194-document-cut.md   protocol, empty deletion list, Waves part
```

**Structure Decision**: one file; the protocol and wave records live together so the fewest documents are created. The
file itself is a dated record that the last wave deletes (it resolves by commit sha afterwards).

## Complexity Tracking

None.
