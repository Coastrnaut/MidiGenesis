# Implementation Plan: Proof D acceptance (24 captured cases, 4 live sends)

**Branch**: `feat/mg-3588-3592-proof-d` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

A captured-case suite drives the four verbs (MG-3589) through the CLI studio route (MG-3588) with the fake claude program
serving stored replies, and compares transmitted bytes, outcome and workspace delta for 24 cases plus the two proof A
round-trip cases. A `studio proof-d record` command turns a project's provider audit and candidate records into the live
evidence record. The live sends themselves are made by the owner, or a person the owner names later (owner decision 91), in the
studio GUI, with the proof run set to D, after a PM GO; this feature only
builds the suite, the record command and the protocol document.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: MG-3588 (route, send guard, call records), MG-3589 (verbs), MG-3590 (CandidateFlow), MG-3591
(planned export for the round trip), tests/tools/fake_claude_cli.cpp (extended with case files), studio CLI
**Storage**: tests/fixtures/proof_d/cases/<case-id>/ (case.json, reply.txt, expected_request.txt); live run folder
out/proof-d/<run-id>/ (gitignored); record docs/lab/engineering/reports/proof-d-record.md
**Testing**: `test_proof_d_cases` (offscreen; drives the verb panel and preview with the fake claude, 26 lines),
`core.proof_d_cases` (Qt-free half: request bytes from the verb layer and reply.txt fed directly, no program start; runs in the core suite; the zero-call proof is the GUI half's), `cli.proof_d_record`
(record command on a synthetic audit)
**Target Platform**: Windows x64 of record
**Project Type**: desktop app + CLI
**Performance Goals**: suite under 120 s offscreen
**Constraints**: zero real calls (the real `claude` program is never on the search path of the test; the fake is passed
by absolute path and the test fails when any other program starts); no transcripts, credentials, key or request-log
files committed
**Scale/Scope**: 26 cases, 4 live sends

## Constitution Check

- Offline default / consent / no silent fallback: pass (suite is offline; live sends need consent, preview and GO).
- No fabricated evidence: pass (mocks never count as real models; the record marks fake-claude results as captured).
- Qt-free core: pass (core half Qt-free).

Post-design re-check: pass.

## Project Structure

```text
specs/3592-mg-3592-proof-d-cases/ plan.md research.md data-model.md quickstart.md contracts/proof-d.md tasks.md
```

```text
tests/fixtures/proof_d/cases/<case-id>/     NEW  26 case folders (c-01..c-06 create, a-01..a-06 ask, s-01..s-06 section, g-01..g-06 global, ra-035, ra-002)
tests/fixtures/ai_verbs/industrial-small.mgchart  the 24 cases' synthetic song (MG-3589, no holdout); 035/002 read from tests/fixtures/chart
tests/tools/fake_claude_cli.cpp             EDIT case mode: MG_FAKE_CLAUDE_CASE=<dir>; refuses a request whose case id differs
tests/core_standalone/proof_d_cases_check.cpp           NEW  core.proof_d_cases
tests/gui/test_proof_d_cases.cpp            NEW  test_proof_d_cases
src/cli/studio/studio_proof_d.cpp           NEW  `studio proof-d record --project <dir> --run <id>`
tests/cli/test_proof_d_record.cpp           NEW  cli.proof_d_record
specs/3592-mg-3592-proof-d-cases/protocol.md NEW live protocol (steps, stop rules, cap accounting)
```

**Structure Decision**: the same case files feed the Qt-free and the GUI halves so the expected bytes have one home.

## Complexity Tracking

None.
