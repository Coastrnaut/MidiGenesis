# Implementation Plan: MG-307 Music co-creation research

**Branch**: `worktree-agent-a942cfb8dfc64f914` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Summarize seven primary human-AI music co-creation studies (S326..S332) in `docs/round3/research/music-co-creation.md`:
study table with method, sample, verification level (matching the register), findings, limits, implications and
owning features, plus a synthesis table of themes supported by at least two studies each. Add an MG-307 checker
profile and self-test cases.

## Technical Context

**Language/Version**: Python 3.10+ standard library; Markdown.
**Primary Dependencies**: `scripts/round3_research_check.py`.
**Storage**: register S326..S332 (with `sample` field); note under `docs/round3/research/`.
**Testing**: CTest `research.round3_mg307`; self-test cases.
**Target Platform**: Windows x64; offline checker.
**Project Type**: research documentation + governance tooling.
**Performance Goals**: checker < 10 s.
**Constraints**: primary studies only; verification level declared and matched; paraphrase; no PDFs committed.
**Scale/Scope**: 7 studies, 4+ themes.

## Constitution Check

| Principle | Status |
|---|---|
| II Offline | Pass. |
| III Modular | Pass: no product code. |
| V Test-first | Pass: self-test red first. |
| VI Honest claims | Pass: studies of other tools are not MidiGenesis evidence; abstract-level claims restricted; unverified details labelled. |
| VII Provenance | Pass: paraphrase, no copied text or figures; no artist imitation implications. |

Re-check after design: pass.

## Project Structure

```text
docs/round3/research/music-co-creation.md
docs/research/sources.json, source-register.md   # + S326..S332
scripts/round3_research_check.py                 # + MG-307 profile
tests/scripts/test_round3_research_check.py      # + MG-307 cases
tests/CMakeLists.txt                             # + research.round3_mg307
.autonomy/evidence/MG-307/
```

## Complexity Tracking

None.
