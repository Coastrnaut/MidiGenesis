# Implementation Plan: MG-581 Handoff and next steps

**Branch**: `581-mg-581-handoff-and-next-steps` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/581-mg-581-handoff-and-next-steps/spec.md`

## Summary

`docs/round3/handoff.md` (status, release hold, source revision, resume block, one-shot prompt, open work table,
owner actions table, known limitations with evidence paths, prioritised backlog), checkpoint
`.autonomy/checkpoints/2026-12-01-01.md`, and `scripts/handoff_check.py` (`--self-test`) registered as
`governance.handoff` and `governance.handoff_negative`. The README status table and the packaging document link the
handoff.

## Technical Context

**Language/Version**: Python 3.10+ standard library; Markdown
**Primary Dependencies**: `scripts/ledger.py` (REAL_GATES) read-only import
**Storage**: reads `docs/round3/handoff.md`, `.autonomy/checkpoints/*.md`, `.autonomy/ledger.json`
**Testing**: CTest governance; self-test mutates temp copies
**Target Platform**: Windows x64 and hosted CI (offline)
**Project Type**: documentation + governance tooling
**Performance Goals**: under one second
**Constraints**: read-only; no network; never edits the ledger
**Scale/Scope**: 581 IDs, about 40 open items and 24 owner sub-gates

## Constitution Check

| Principle | Status |
|---|---|
| V Evidence | pass: checker test-first; limitations cite existing evidence |
| VI Honest claims | pass: open work and owner actions listed from the live ledger; no quality or release claim |
| VII Privacy | pass: no personal paths, no e-mail, no attribution text in the prompt |

Post-design re-check: no violations.

## Design

- Handoff sections (exact headings): `## Status`, `## Resume`, `## One-shot prompt for the next session`,
  `## Open work`, `## Owner actions`, `## Known limitations`, `## Future backlog`.
- Rules: H1 status names "research preview", "HOLD", a 40-hex or 8+ hex revision; H2 resume section has a fenced block
  containing each required command; H3 prompt section fenced block without attribution patterns
  (`quality_gate.ATTRIBUTION`) and naming CLAUDE.md, the ledger and the checkpoint; H4 every not-pass ledger ID appears
  in `## Open work` (holds MG-010/MG-135 must show "hold"); H5 every pending/blocked REAL_GATES sub-gate appears in
  `## Owner actions`; H6 limitations table rows: topic, statement, evidence path in backticks that exists; required
  topics (CI, performance, accessibility, undocked, package, owner validation, real-provider); H7 backlog has at least
  5 numbered items each naming an MG ID or evidence path; H8 the newest checkpoint has a `Next action` line and
  some checkpoint (the handoff checkpoint) links the handoff and contains `git pull --ff-only origin main` (later lead
  checkpoints in the usual format stay valid); H9 no user-profile path or e-mail.
- Information output: IDs listed as open that are now pass.

## Project Structure

```text
docs/round3/handoff.md
.autonomy/checkpoints/2026-12-01-01.md
scripts/handoff_check.py
tests/CMakeLists.txt                               governance.handoff, governance.handoff_negative
README.md, docs/release/packaging.md               links to the handoff
docs/round3/research/mg-581-handoff-and-next-steps.md, docs/research/sources.json (rationale)
.autonomy/evidence/MG-581/
```

## Complexity Tracking

None.
