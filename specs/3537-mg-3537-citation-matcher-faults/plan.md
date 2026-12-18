# Implementation Plan: Citation matcher faults are fixed

**Branch**: `feat/mg-3536-3537` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Research fixed the faults in its own tools on research/paper (RP-735): the literature search client
`docs/lab/paper/tools/oa.py` (10779d87b), precise citation matching `reread_audit.py cites --precise` (8f50caf6a), and
link-field and shared-author checks in `integrate.py` (9aa264845). Engineering does not copy or re-implement them
(lead decision 2026-12-18). This feature maps RP-735's list to planted cases, runs each case through the old and the
new tool offline, checks that counting does not move, and records the result so the lead can record MG-3537 from a
gate whose revision contains the three commits.

## Technical Context

**Language/Version**: Python 3 (`python -I`), research-owned tools; no product code.
**Primary Dependencies**: standard library only.
**Storage**: none on engineering branches; scratch outputs in the session scratchpad.
**Testing**: research's planted self-tests (`reread_audit.py selftest`, `oa.py selftest`,
`test_integrate_redteam.py`) on the new tools; a scratch runner feeding the same planted inputs to the old tools
(from the commits' parents); one planted bad field in a scratch copy of a claim file.
**Target Platform**: Windows dev machine, offline.
**Project Type**: verification and record.
**Constraints**: no network (the client's planted calls use a stand-in opener and a made-up key), no spend, no real
key read, scratch tree restored after every run; never touch out/r6-holdout.
**Scale/Scope**: 9 matcher cases, 7 search-client cases, 1 planted field, 20 claims for the plain-matcher comparison.

## Constitution Check

- Qt-free core: untouched. Pass.
- Python only in the named exceptions: nothing is added to the repository; `scripts/experiments/citations.py` is not
  changed; no hashing is added. Pass.
- Offline default and secrets: no outbound call; the planted key is made up and the client's own check confirms it is
  never printed or logged. Pass.
- Research boundary: research owns the tools; engineering verifies and records. Pass.
- Historical freezes: counted outputs byte-identical (SC-004). Pass.

Post-design re-check: unchanged, pass.

## Project Structure

```text
specs/3537-mg-3537-citation-matcher-faults/
├── spec.md
├── plan.md
├── research.md
├── data-model.md      # fault list -> planted case or "left with research"
├── quickstart.md      # commands and recorded result
├── checklists/
├── tasks.md
└── analysis.md
```

No engineering source changes. **Structure Decision**: spec folder only.

## Complexity Tracking

None.
