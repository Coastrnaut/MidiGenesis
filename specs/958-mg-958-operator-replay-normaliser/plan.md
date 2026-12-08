# Implementation Plan: Operator agent-free replay with its normaliser, and op report (MG-958)

**Branch**: `feat/mg-956-959-orchestration-3` | **Date**: 2026-12-08 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/958-mg-958-operator-replay-normaliser/spec.md`

## Summary

tools/evidence/op_replay.cpp ports studio.py `op_replay`, `Normalizer`, `blob`, `same_content`, `replay_inputs`,
`place_input`, `template_ok`, `provider_of`, `replay_step`, `files_problem`, `script_check`, `replay_rejections`,
`revalidate` and `op_report`, plus the `replay <session>/transcript.jsonl` alias of studio.py's main. It reuses the
MG-956/957 session, template table, child start, version records and request checks, and the MG-908 verifier for the
chain check. Test evidence.r7_op_replay: each tool replays its own copy of the dev sessions and the planted copies; the
printed results, replay-report.json and the transcripts after replay compare byte for byte.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: MG-956/957 op module; MG-908 verifier; scripts/experiments/studio_volatile.json (read only)

**Storage**: `<fresh>/replay-report.json` (indent 2, sorted, final newline); session appends; `<session>/replay-check/`

**Testing**: CTest `evidence.r7_op_replay` (tests/r6/r7/op_check.py `--case replay`)

**Target Platform**: Windows x64 of record; Linux/macOS development

**Project Type**: command-line repository tooling

**Performance Goals**: none (one child at a time)

**Constraints**: only offline/mock/replay providers re-run; nothing runs before the chain verifies; Qt-free, offline

**Scale/Scope**: about 400 lines

## Constitution Check

| Principle | Status |
|---|---|
| II. Offline | Pass: a replay never runs a remote provider (REPLAY_PROVIDER), never records consent or spends. |
| V. Evidence | Pass: oracle comparison on dev sessions and planted copies only. |
| VI. Honest quality | Pass: mismatch is a verdict; cross-build replays carry identity_evidence false. |

No violations.

## Project Structure

```text
tools/evidence/op_replay.cpp (new), op.h (declarations), op_verbs.cpp (verb table and alias)
tests/r6/r7/op_check.py (case replay), tests/evidence/CMakeLists.txt (evidence.r7_op_replay)
```

## Research condition 10 and 5

Keys read: studio_volatile.json `json_keys`, `presence_only_files`, `version` (required: a missing key is an internal
error, as studio.py's KeyError); the recorded records' fields (own transcript, required where studio.py indexes them:
`seq`, `sha256`, `code`; optional where it uses `.get`); `studio replay` envelope `result.outcome` (optional, null; emitter
src/cli/studio_script.cpp). Refusals keep studio.py's codes: op.replay.unverified, op.replay.fresh_not_empty,
op.replay.build_mismatch (exit 7), op.io.input (exit 3).

## Path map (rule 5.3)

| Old path | New command | Tests | Code-identity fields |
|---|---|---|---|
| `studio.py op replay\|report`, `studio.py replay <transcript>` | `mg_evidence op replay\|report`, `mg_evidence op replay` with `--session/--sessions` | evidence.r7_op_replay | none |

## Complexity Tracking

None.
