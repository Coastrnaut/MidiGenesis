# Implementation Plan: real_validation CLI MIDI parity (MG-1219)

**Branch**: `feat/mg-1215-1219-rv-cli` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

Both backends already end in the same song writer (`SongKeeper::keep`) and the same workflow code; only the provider
behind the requests differs. This feature (1) makes `SongKeeper::begin` append ` --backend cli` to the command column
on CLI runs, (2) keeps aisong CLI songs in the arm `<provider>-cli`, (3) adds `final.song_sha256` and
`final.plan_sha256` to the aisong result on both backends, and (4) adds an offline parity test comparing an API mock
run with a CLI fake run on the same scripted answers (aisong files and fullsong tool_use window outcomes), plus a CLI
`--keep-copy` verify.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: MG-1215 backend, SongKeeper, keep-copy verify |
**Storage**: out/ songs folders (index.csv unchanged) | **Testing**: tests/qt/test_real_validation_cli.cpp |
**Constraints**: index columns unchanged; API rows unchanged; no real `claude` | **Scale**: ~20 lines of code, one test

## Constitution Check

| Principle | Status |
|---|---|
| II Evidence integrity (mocks never count as real) | Pass: fakes are `mock: true`; the proof is a plumbing proof |
| Historical fixture hashes preserved | Pass: API index rows and song bytes unchanged |
| Qt-free core | Pass: no core change |

## Project Structure

```text
tests/tools/real_validation.cpp
tests/qt/test_real_validation_cli.cpp
```

Post-design re-check: unchanged, all pass.
