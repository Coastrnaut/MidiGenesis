# Implementation Plan: Clear key problems, error remedies and a setup summary before connecting (MG-1303)

**Date**: 2026-12-31 (replaces the plan of 2026-12-22) | **Spec**: [spec.md](spec.md)

## Summary

1. **AC-1**: src/gui/ai_connection.cpp: "no models" leaves the set that closes the dialog as unreachable. Closing the dialog after it counts as after "no access". The key test of the AI settings says `key.invalid` for it.
2. **AC-2**: `messageWithRemedy(failure)` in resilience.h, on top of `adviseFailure`; the billing text of `adviseFailure` names credit. Shown by the AI verbs tab (`SendOutcome::shownText` beside `failureText`, which records keep), the check in the AI settings and the plan of Compose with Claude.
3. **AC-3**: `CliStudioRoute::setupSummary()` and `turnOn(sha256)`; the settings panel shows the summary under the box with the button "Turn on Claude Code". The confirmation is stored as `setup_confirmed` in the route settings, written only when set.

## Constitution Check

- Offline and safe: nothing is sent or started by any part; turning Claude Code on is stricter than before; no refusal is loosened. PASS
- Privacy: the summary holds the program's path and folder, shown on this computer only; the settings keep only its hash and the time. PASS
- Qt-free core: the remedy is in mg_core. PASS

## Tests

`backlog.cap_0017.ac01_...`, `ac02_...`, `ac03_...` in tests/online_offer.cmake run one slot each of test_ai_connection_e2e, test_verb_reply_kept and test_cli_send_preview, offscreen, with stand-ins. tests/unit/test_resilience.cpp checks every kind.
