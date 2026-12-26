# Implementation Plan: Small messages and records say what happened

**Branch**: `feat/mg-4362-small-truths` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

Eight small, independent changes: two ledger notes with a header comment (US1, US4), a `spoke` field (US2), named delete errors (US3), a durable
'send' line before the send (US5), named replay settings (US6), an own message for unreadable locks (US7), and a window test (US8).

## Technical Context

**Language/Version**: C++20; Qt-free core for US5 and US6 (`src/orchestration`, `src/ai`); Qt for US3, US7, US8 (`src/qt`, `src/gui`); CLI for US2.
**Dependencies**: none new (the OS flush through the existing platform seam). **Storage**: factory `events.jsonl` (same lines), audit records
(optional fields). **Testing**: offline; GUI tests with `QT_QPA_PLATFORM=offscreen`. **Platform**: all three.

## Constitution Check

- Offline default, no AI text changed (the request and its hash are unchanged): pass.
- Spending (US5): stricter only (no send without a durable line); no cap, key or resend change: pass.
- Fixture hashes: audit fields are optional and added only to new records; factory event bytes unchanged: pass.

Checked again after the design: no change. Checked again on 2026-12-25 for the Models panel: local message only, no key in it, no real key store in a test: pass.

**Built on 2026-12-25 (branch `feat/mg-4965-4362-ask-and-say`)**: only the Models panel of US3. US2, US6, US7 and US8 are open; US5 waits for the lead; US1 and US4 are closed.

## Design

| US | Place | Change |
|----|-------|--------|
| 1 | `include/midigenesis/orchestration/role_output_budget.h`; ledger MG-2980 | header line "no caller in this version"; lead's note |
| 2 | `src/cli/studio/studio_critique.cpp:272` | `out["spoke"] = report.provenance.calls >= 1`; text line when false |
| 3 | `src/gui/panels.cpp` `ModelManager::removeApiKey` | the delete's own result; the status line names the reason and whether the key is still stored |
| 3, elsewhere | `src/qt/ai_account.cpp`, `src/gui/ai_settings_page.cpp` | MG-4823 (AI settings page) and MG-4824 (local connection), branch `feat/mg-4823-key-removal-says-true`; not touched here |
| 4 | `include/midigenesis/qt/library.h:60`; ledger MG-105 | header line; lead's note |
| 5 | `src/orchestration/factory_record.cpp:515-519` (+ platform flush seam) | OS flush after the append; `factory.record_not_durable` |
| 6 | `src/ai/consent/audit.cpp:125-129, 152, 511-526` | store the four settings; compare and name them |
| 7 | `src/gui/ai_song_flow.cpp:461-464`, `composer_session.cpp:318-324` | when the reason is `region:malformed`, its own text |
| 8 | `tests/gui/` | window test of `doc.lock_warning.song_changed` |

## Same place, other ids

MG-2980, MG-1459, MG-4036 (critique send rights), MG-169, MG-105, MG-2321, MG-3659, MG-4107 (factory_cells, same records), MG-4170, MG-625, MG-1254,
MG-1330, MG-4043, MG-4045, MG-4077, MG-3931, MG-2213. Shared files: `audit.cpp`, `factory_record.cpp`, `ai_song_flow.cpp`, `composer_session.cpp`,
`ai_account.cpp`, `studio_critique.cpp`.

## Project Structure

```text
src/cli/studio/studio_critique.cpp   src/qt/ai_account.cpp   src/gui/ai_settings_page.cpp   src/gui/ai_song_flow.cpp
src/orchestration/factory_record.cpp   src/ai/consent/audit.cpp   include/.../role_output_budget.h   include/.../qt/library.h
src/gui/panels.cpp   tests/gui/test_mg4362_panel_key_removal.cpp
tests/cli, tests/qt, tests/orchestration, tests/ai, tests/gui (one test each, names in spec)
```

## Complexity Tracking

Eight places in one id: kept together because each is one small change with one test, and the row groups them. A task per story allows a split.
