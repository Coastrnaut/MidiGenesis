# Implementation Plan: Pinned model id in audit and run records (MG-657)

**Branch**: `feat/mg-657-pinned-model-id` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/657-mg-657-pinned-model-id-in-audit-and-run-records/spec.md`
(R6-044; preamble sha256 `dc8e36199b71732cec657869ad5e9ba191f1385fbd008fde4e8bcef0da7026e0`; claims-code item 3, RP-168;
paper reason C11-R2, moves no claim reason).

## Summary

Pinning an exact Claude model id is already on main (`selectPinnedModel`, `ClaudeConnector::setPinnedModel` in
src/ai/claude_connect.cpp, commits 46b50a0f and dde52f17). This feature closes what remains:

1. A Qt-free **model selection record** (`ModelSelectionRecord`, src/ai/claude_connect.cpp) with the selection reason
   (`pinned` | `newest` | `best_available` | `none`), the selected id, the pinned id, the human reason, the announcement
   and the capability-probe result. `ClaudeConnector::commit` fills it into `ConnectResult::selection`; an unpinned
   connect also carries `ConnectResult::announcement = "model not pinned; using <id>"`, which is put first in
   `ConnectResult::notices` so the existing connect surface shows it before any message call.
2. The capability-probe result comes from src/ai/model_parameters.cpp (`capabilityProbeResult()` returns the constant
   `kCapabilityProbeNotProbed` = `not_probed`, declared in claude_connect.h because model_parameters.h includes it: MidiGenesis sends no probe request; capabilities are declared from the Models API or the documented
   capability table, the existing contract of include/midigenesis/ai/provider.h).
3. The session audit (src/ai/audit.cpp) gets `SessionAudit::modelSelection` (JSON `model_selection`, the run-record
   fragment) and four new per-record fields `selection`, `pinned_model`, `pin_held`, `capability_probe`, added to
   `kAuditRecordFields` and to docs/guides/privacy-security.md (`docs.audit_fields`).
4. `RecordingProvider::send` stamps every record from `audit_.modelSelection` (absent: `none`). In a pinned run it
   refuses a request whose model differs from the pinned id **before** the inner provider sees it (failure code
   `connect.pinned_unavailable`, kind `PolicyRefused`, record `pin_held: false`); when the provider serves a different
   id it records `pin_held: false` with `requested_model` = pinned id.
5. `selectionRecordToJson` / `selectionRecordFromJson` give the run-record fragment the studio CLI (R6-061, not yet on
   main) and experiment runners embed.

The named test `core.r6_pin_model` (Qt-free, tests/core/CMakeLists.txt) drives the connector with a mock models port
over fixture model lists (tests/r6/pin_model/) and the audited scripted mock provider.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets.

**Primary Dependencies**: mg_core `ai` module only (claude_connect, model_parameters, audit, provider), core/json, core/result.

**Storage**: None new (session audit JSON gains fields; fixtures are JSON files read by the test).

**Testing**: CTest `core.r6_pin_model` (`mg_core_tests r6_pin_model_check`, fixtures `tests/r6/pin_model/`); existing
`core.claude_connect`, `core.provider_ops`, `core.model_parameters*` and `docs.audit_fields` stay green.

**Target Platform**: Windows x64 native.

**Project Type**: Desktop application with CLIs (single CMake project); this feature changes the core library.

**Performance Goals**: n/a (a few string fields per audit record).

**Constraints**: mg_core Qt-free and network-free; offline, zero outbound connections, 0 USD; no API key in any record
(pinned ids pass through the existing key redaction); mock records stay `mock: true`.

**Scale/Scope**: 3 headers, 3 sources, 1 guide table row, 1 test program, 2 fixtures, 1 CMake registration.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake only. |
| II Local-first, offline, deterministic core | Pass: core-only, no network, mock models port and scripted mock provider in tests. |
| III Modular engines, safe optional integrations | Pass: no silent model switch; a pinned run refuses a wrong-model call instead of sending it. |
| IV Verified MIDI correctness | n/a (no MIDI change). |
| V Test-first | Pass: `core.r6_pin_model` written first and must fail before implementation (missing symbols / fields). |
| VI Honest quality, no unsupported claims | Pass: capability probe reported as `not_probed`, never as measured. |
| VII Provenance, privacy, license | Pass: records tie runs to a model version; no credentials; MIT kept; no attribution. |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/657-mg-657-pinned-model-id-in-audit-and-run-records/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/model-selection-record.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_connect.h     # SelectionReason, ModelSelectionRecord, announcement, JSON helpers, ConnectResult fields
src/ai/claude_connect.cpp
include/midigenesis/ai/model_parameters.h   # kCapabilityProbeNotProbed, capabilityProbeResult()
src/ai/model_parameters.cpp
include/midigenesis/ai/audit.h              # AuditRecord fields, kAuditRecordFields, SessionAudit::modelSelection
src/ai/audit.cpp                            # JSON write/read, RecordingProvider stamping and pinned-model refusal
docs/guides/privacy-security.md             # Recorded fields table
tests/core_standalone/r6_pin_model_check.cpp
tests/r6/pin_model/models.json, models_newer.json
tests/core/CMakeLists.txt                   # core.r6_pin_model
tests/gui/test_connect_claude_dialog.cpp    # existing suite: expects the announcement after the connected status
```

**Structure Decision**: single project; all code in mg_core `ai` (Qt-free). audit.cpp is touched beyond the prompt's
two files because the audit record is where the fields must land (FR-003); recorded as a deviation-free design note.

## Assumptions

- A1: Field names are snake_case and stable: `selection`, `pinned_model`, `pin_held`, `capability_probe` on records;
  `model_selection` at audit top level with `selection`, `model`, `pinned_model`, `reason`, `announcement`,
  `capability_probe`.
- A2: The audit format version stays 2: the new fields are additive and older files read with defaults
  (`selection: none`, `pin_held: true`, `capability_probe: not_probed`), the same practice as `requested_model`.
- A3: The wrong-model refusal reuses the existing code `connect.pinned_unavailable` (no new diagnostic code) with
  failure kind `policy_refused`; it is not retryable and never resent.
- A4: `pin_held` is `true` for unpinned and `none` runs (nothing to hold); `false` only when a pin exists and the
  requested or served id differs from it.
- A5: The announcement is placed in the connect result (and first in its notices); a connect surface prints it before
  any message call. Pinned connects carry no announcement (the status text already names the pinned id).
- A6: The Qt provider chain sets `SessionAudit::modelSelection` from the saved connect result in a later wiring change;
  until then records written by the GUI chain read `selection: none` (Known issue K1).
- A7: The run-record fragment is the JSON of `ModelSelectionRecord`; the studio CLI (R6-061/R6-064) embeds it when it lands.

## Known issues

- K1 (MEDIUM): Qt provider chain wiring (src/qt/provider_factory.cpp, outside this feature's Qt-free boundary) does not
  yet copy the saved selection into `SessionAudit::modelSelection`; follow-up for the Round 6 studio CLI features.
- K2 (LOW): The workspace's persisted per-exchange audit rows (provider_audit, migration 0003) keep their schema.

## Complexity Tracking

None.
