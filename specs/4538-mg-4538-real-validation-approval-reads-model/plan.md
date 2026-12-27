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
**Scale/Scope**: six files under tests/tools and four test files

## Constitution Check

- Offline default and consent: strengthened; no new request. PASS
- No silent fallback: a denied run does not go on with the local model or offline. PASS
- Qt-free core: `mg_core` is untouched. PASS
- Tests with mocks are never called real evidence. PASS

## Design

| Command | Contacts Claude | Model asked | Shared options it takes |
|---|---|---|---|
| `production` | always | `--claude-model`, else its default | approval, mock, song |
| `connect` | unless `--claude no` | `--pin-model`, else `newest-opus` | approval, mock |
| `resume` | `--provider claude` | `--model`, else the provider's default | approval, model |
| `resolve` | never; it only records a decision | as `resume`, asked for `--choice retry` | approval, model |
| `bench`, `aisong` | `--provider claude` | `--model`, else the provider's default | approval, mock, model, song |
| `fullsong` | `--provider claude`, or the CLI backend | `--model`, else the provider's default | the same and `--variant` |
| `spend-total`, `gen-census`, `gen-replay`, `fullsong-summary`, `dry-compare` | never | - | none; own row only |

- approval: allowance-usd, authorization, backend, budget-profile, cap, consent, out, preflight, require-authorization, share, spend-file
- mock: key-ring-ledger, mock, now-utc, vault-prefix; model: model, provider; song: dry-run, experiment, songs-root

1. The option table gives each command the groups it reads plus its own row. There is no list of common names any more.
2. The approval check takes provider and model from the table above. The cap is lowered for mode paid as before; `production` and
   `connect` are now mode paid.
3. A given-up held request is decided in `production` before the preflight and before a lane or a key: the campaign is opened, the
   decision is recorded, and the command ends. It never makes a campaign.
4. The accepted verdict of `production` names the local model beside the record's id.
5. The stand-ins for claude carry a mark in their program file (tests/tools/cli_bridge/claude_stand_in.h). A mock run reads the named
   files and stops when the mark is missing. The file is never started to find out.
6. `provider_smoke` runs the check of src/ai/authorization.cpp at the start of its run function, before the key file, folder and requests.

## Project Structure

```text
tests/tools/real_validation.cpp
tests/qt/test_real_validation_authz.cpp
tests/qt/test_real_song_production.cpp
```

## Complexity Tracking

None.
