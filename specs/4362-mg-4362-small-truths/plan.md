# Implementation Plan: Small messages and records say what happened

**Branch**: `feat/mg-4362-small-truths` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

Eight small, independent changes: two ledger notes with a header comment (US1, US4), a `spoke` field (US2), named delete errors (US3), named
replay settings (US6), an own message for unreadable locks (US7), and a window test (US8). US5 (a durable 'send' line) is struck.

## Technical Context

**Untested, never opened by a test**: the places that open the computer's real key store: `ConnectClaudeDialog::forStudio`, the "Claude keys..." button
(`src/gui/provider_studio.cpp:219`) and the check of the local connection (`src/gui/ai_connection_wiring.cpp:134`)

**Language/Version**: C++20; Qt-free core for US6 (`src/ai`); Qt for US3, US7, US8 (`src/qt`, `src/gui`); CLI for US2.
**Dependencies**: none new. **Storage**: two fields and a reason in new critique records; audit records unchanged. **Testing**: offline; GUI tests with `QT_QPA_PLATFORM=offscreen`. **Platform**: all three.

## Constitution Check

- Offline default, no AI text changed (the request and its hash are unchanged): pass.
- Spending: nothing here sends or books (US5 is struck): pass.
- Fixture hashes: audit records and factory events unchanged: pass.

Checked again after the design: no change. Checked again on 2026-12-25 for the Models panel: local message only, no key in it, no real key store in a test: pass.

**Built on 2026-12-25 (branch `feat/mg-4965-4362-ask-and-say`)**: only the Models panel of US3. US2, US6 and US8 are on
`feat/mg-4362-rest`; US7 goes on top of MG-4740; US5 is struck; US1 and US4 are closed.

## Design

| US | Place | Change |
|----|-------|--------|
| 1 | `include/midigenesis/orchestration/role_output_budget.h`; ledger MG-2980 | header line "no caller in this version"; lead's note |
| 2 | `src/cli/studio/studio_critique.cpp` `cmdCritiqueRun`, `cmdCritiqueList`, `cmdCritiqueShow` | `spoke` (an answer came back), `used`, `why_not` for a role critic; list and show say it in one word group, "not known" for old records |
| 3 | `src/gui/panels.cpp` `ModelManager::removeApiKey` | the delete's own result; the status line names the reason and whether the key is still stored |
| 3, elsewhere | `src/qt/ai_account.cpp`, `src/gui/ai_settings_page.cpp` | MG-4823 (AI settings page) and MG-4824 (local connection), branch `feat/mg-4823-key-removal-says-true`; not touched here |
| 4 | `include/midigenesis/qt/library.h:60`; ledger MG-105 | header line; lead's note |
| 5 | struck | one added check in `tests/core_standalone/factory_drills_check.cpp`: the attempt record is on the disk when the send starts |
| 6 | `src/ai/consent/audit.cpp` `ReplayProvider::send` | on a mismatch: try the possible recorded settings against the stored fingerprint; name what is proven |
| 7 | `src/gui/composer_session.{h,cpp}` (`LockInTheWay`, `lockObstacleOf`, `StartingScore::refusal`), `src/gui/ai_song_flow.{h,cpp}` | the refusal carries `readable` beside its text; five messages choose by it; `lockInTheWayOf` keeps returning text; on top of MG-4740 |
| 8 | `tests/gui/` | window test of `doc.lock_warning.song_changed`; no code change |

## Same place, other ids

MG-2980, MG-1459, MG-4036 (critique send rights), MG-169, MG-105, MG-2321, MG-3659, MG-4107 (factory_cells, same records), MG-4170, MG-625, MG-1254,
MG-1330, MG-4043, MG-4045, MG-4077, MG-3931, MG-2213. Shared files: `audit.cpp`, `factory_record.cpp`, `ai_song_flow.cpp`, `composer_session.cpp`,
`ai_account.cpp`, `studio_critique.cpp`.

## Project Structure

```text
src/cli/studio/studio_critique.cpp   src/ai/consent/audit.cpp   src/gui/panels.cpp   src/gui/composer_session.{h,cpp}   src/gui/ai_song_flow.{h,cpp}
include/midigenesis/orchestration/role_output_budget.h   include/midigenesis/qt/library.h   (header lines only)
tests/cli/studio/critique/critique_check.cpp   tests/core_standalone/{provider_ops_check,factory_drills_check}.cpp
tests/gui/{test_mg4362_panel_key_removal,test_mg4362_song_changed_refusal,test_mg4362_unreadable_locks}.cpp
```

## Complexity Tracking

Eight places in one id: kept together because each is one small change with one test, and the row groups them. A task per story allows a split.
