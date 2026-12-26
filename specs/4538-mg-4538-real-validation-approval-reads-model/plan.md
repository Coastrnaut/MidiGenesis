# Implementation Plan: A paid production run needs a paid approval for the model it uses

**Branch**: `fix/mg-4538-production-approval` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The approval check builds its question from the options the command really reads. One small function says whether a run contacts Claude
and with which model. Options that a command does not read leave that command's list of options, so they are refused before anything else.

## Technical Context

**Language/Version**: C++20 (developer tool, not in the studio)
**Primary Dependencies**: Qt 6 Core and Network as today; no new one
**Storage**: none new
**Testing**: Qt Test in process, scripted stand-in models only (`test_real_validation_authz`, `test_real_song_production`)
**Target Platform**: Windows x64; Linux and macOS build the same file
**Project Type**: command line developer tool
**Constraints**: no real run, no key read, no change of messages, codes or the record's format
**Scale/Scope**: one source file and two test files

## Constitution Check

- Offline default and consent: strengthened; no new request. PASS
- No silent fallback: a denied run does not go on with the local model or offline. PASS
- Qt-free core: `mg_core` is untouched. PASS
- Tests with mocks are never called real evidence. PASS

## Design

| Command | Contacts Claude | Model asked | Options refused now |
|---|---|---|---|
| `production` | always | `--claude-model`, else its default | `--provider`, `--model`, `--variant` |
| `connect` | unless `--claude no` | `--pin-model`, else `newest-opus` | `--dry-run`, `--variant` |
| `resume` | `--provider claude` | `--model`, else the provider's default | `--dry-run`, `--mock`, `--variant` |
| `resolve` | never; it only records a decision | as `resume` | `--dry-run`, `--variant` |
| `bench`, `aisong` | `--provider claude` | `--model`, else the provider's default | `--variant` |
| `fullsong` | `--provider claude`, or the CLI backend | `--model`, else the provider's default | none |

1. The option table gets a list "common names this command does not read". The names for a command are the common names without that
   list, plus the command's own row.
2. The approval check takes provider and model from the table above. The cap is lowered for mode paid as before; `production` and
   `connect` are now mode paid.
3. A given-up held request is decided in `production` before the preflight and before a lane or a key: the campaign is opened, the
   decision is recorded, and the command ends. It never makes a campaign.
4. The accepted verdict of `production` names the local model beside the record's id.

## Project Structure

```text
tests/tools/real_validation.cpp
tests/qt/test_real_validation_authz.cpp
tests/qt/test_real_song_production.cpp
```

## Complexity Tracking

None.
