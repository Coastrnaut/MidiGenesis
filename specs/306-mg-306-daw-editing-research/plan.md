# Implementation Plan: MG-306 DAW editing research

**Branch**: `worktree-agent-a942cfb8dfc64f914` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Compare officially documented multi-track MIDI editing conventions of Ableton Live 12 (S320), Cubase Pro 16 (S321),
Bitwig Studio guide and 6.0 release notes (S323, S324), FL Studio (S325) and Logic Pro alternatives/backups (S322,
bibliographic only, unverified) in `docs/round3/research/daw-editing.md`: convention comparison (8+ rows), alternatives
with trade-offs, MidiGenesis decisions mapped to MG-407..MG-431 and MG-377..MG-391, and an explicit no-copy statement.
Add an MG-306 profile to the shared checker and self-test cases.

## Technical Context

**Language/Version**: Python 3.10+ standard library; Markdown.
**Primary Dependencies**: `scripts/round3_research_check.py`.
**Storage**: register S320..S325; note under `docs/round3/research/`.
**Testing**: CTest `research.round3_mg306`, `research.round3_negative` (new cases).
**Target Platform**: Windows x64; offline checker.
**Project Type**: research documentation + governance tooling.
**Performance Goals**: checker < 10 s.
**Constraints**: official vendor documentation only; paraphrase; no vendor assets; unverified sources flagged.
**Scale/Scope**: about 10 conventions, 5 DAWs, 6 sources.

## Constitution Check

| Principle | Status |
|---|---|
| II Offline | Pass: read-only fetches done earlier; checker offline. |
| III Modular | Pass: no product code. |
| V Test-first | Pass: self-test cases red before the note. |
| VI Honest claims | Pass: vendor docs are intent, not usability evidence; Logic marked unverified. |
| VII Provenance/license | Pass: no copied vendor text, screenshots, icons or code; explicit statement checked. |

Re-check after design: pass.

## Project Structure

```text
docs/round3/research/daw-editing.md
docs/research/sources.json, source-register.md   # + S320..S325
scripts/round3_research_check.py                 # + MG-306 profile
tests/scripts/test_round3_research_check.py      # + MG-306 cases
tests/CMakeLists.txt                             # + research.round3_mg306
.autonomy/evidence/MG-306/
```

## Complexity Tracking

None.
