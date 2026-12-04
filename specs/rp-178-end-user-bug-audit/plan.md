# Implementation Plan: End-user bug and usability audit (RP-178)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

## Summary

Eight parallel auditor agents, one per area (FR-001), walk end-user flows on copies of the shipped Release programs
and read code and tests, each writing one area file under `docs/lab/eng-support/bug-audit/`. The lead re-runs every
blocker/major reproduction (FR-006), dedups against Round 6, the Round 7 backlog and the queued chores (FR-005),
writes `summary.md` (FR-008) and hands each verified finding to the engineering session (FR-009). Doc-only research:
no product change (FR-010).

## Technical Context

**Language/Version**: Markdown deliverables; shell (Git Bash) and `python -I` helper commands for reproductions
**Primary Dependencies**: Release programs copied to `out/rp178/bin/` (built from main 04c1082c, 2026-12-04 11:19),
Qt 6.11.1 msvc2022_64 runtime on PATH (`C:/Qt/6.11.1/msvc2022_64/bin`), the repository tests and docs read-only
**Storage**: area files in `docs/lab/eng-support/bug-audit/`; scratch in gitignored `out/rp178/<area>/`
**Testing**: finding-format check (quickstart step 3); `grep -c "\- \[ \]"` on checklists; quality gate scan
**Target Platform**: Windows 11 x64, offline
**Project Type**: research audit (documentation)
**Performance Goals**: every program run limited to 120 s (Clarification 3)
**Constraints**: offline; mock providers only; never the real key file; no LM Studio; studio window only with
`QT_QPA_PLATFORM=offscreen` and a timeout (it is a windowed program and would otherwise open on the owner's desktop);
user profile redirected (`APPDATA`, `LOCALAPPDATA`, `USERPROFILE` set to `out/rp178/<area>/profile`) where possible
**Scale/Scope**: 8 areas; expected 20-80 findings

## Constitution Check

| Principle (constitution / CLAUDE.md) | Status |
|---|---|
| Offline default, zero outbound connections | PASS: no provider, mock only, no network commands |
| Research never implements product changes | PASS: writes only docs/lab/eng-support/bug-audit/, specs/rp-178-*, out/ |
| No credentials in work | PASS: real key file never read; fake keys only where a flow needs a string |
| No human study | PASS: automated and code-trace evidence only |
| Do not disturb gates/slots | PASS: binaries copied once to out/; no build, no writes to build/ or slots |
| No AI attribution, T10 wording | PASS: checked by quality gate scan before commit |

Post-design re-check: PASS (no design element adds network, product or slot writes).

## Project Structure

```text
specs/rp-178-end-user-bug-audit/   spec, plan, research, data-model, contracts/, quickstart, tasks, status
docs/lab/eng-support/bug-audit/
  BRIEF.md                         common auditor brief (lead)
  area-1-first-run.md  area-2-workspace.md  area-3-midi-render.md  area-4-mgl.md
  area-5-orchestration.md  area-6-cli-mcp.md  area-7-coverage.md  area-8-docs.md
  verification.md                  lead re-runs (FR-006)
  summary.md                       merged result + handoff record (FR-008/009)
out/rp178/bin/                     program copies (gitignored)
out/rp178/<area>/                  scratch profiles and outputs (gitignored)
```

**Structure Decision**: one file per auditor (FR-011); shared files written only by the lead.

## Phases

1. Brief: lead writes BRIEF.md (finding format = contracts/finding-format.md, environment, rules).
2. Audit: 8 agents in parallel (doc-only, not bound by the build-slot cap), each its own area file.
3. Verify: lead re-runs blocker/major reproductions into verification.md; dedup; merges duplicates.
4. Handoff: one message to engineering per batch, grouped by placement; replies recorded in summary.md.
5. Close: summary, status.md, ledger, converge, commit and push.
