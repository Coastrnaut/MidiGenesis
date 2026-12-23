# Implementation Plan: A replay notices a different tool result (MG-4170)

**Branch**: `fix/recheck-rest-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`requestHash` (src/ai/consent/audit.cpp:100-108) fingerprints each turn as `{role, text}`. A tool loop's result turn has
empty text (src/ai/provider/toolloop.cpp:192), so `ReplayProvider::send` (audit.cpp:425) cannot see a changed tool
result or tool call. A versioned fingerprint is added:
- version 2 also covers each turn's tool calls and tool results;
- the session audit records and compares version 2;
- each record says its version, and records without one read as version 1;
- every other user keeps version 1, so its values do not change.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core (ai audit, tool loop), mg_studio_cli and mg_mcp (role run), no Qt

**Storage**: the session audit JSON gets a new per-record field `request_hash_version`. The format number stays 2 (as in
MG-677), and older readers ignore unknown fields.

**Testing**:
- Core: tests/core_standalone/provider_ops_check.cpp (CTest `core.provider_ops`).
- User's way: a new tests/cli/studio/roles/replay_tool_results_check.cpp (CTest `core.mg4170_replay_tool_results`), run
  through the studio command line in-process, as `core.r6_studio_role_run` does.
- Fields doc: `docs.audit_fields`.

**Target Platform**: Windows x64 of record; Linux and macOS compile the same code

**Project Type**: Qt-free core library plus studio command line

**Performance Goals**: no measurable change (one hash per request)

**Constraints**:
- Version-1 values unchanged for every other user (FR-006).
- MG-1214: content blocks are never hashed.
- No provider call.

**Scale/Scope**: 3 source files (audit.h, audit.cpp, privacy-security.md), 3 test files (provider_ops_check.cpp, the new
check, roles.cmake)

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: C++/CMake |
| II Offline deterministic core | Pass: no network; the fingerprint is canonical JSON |
| III Safe integrations | Pass: replay only, mock-labelled, 0 USD |
| V Proportionate verification | Pass: user's-way role replay with a planted fault, plus core steps |
| VI Honest quality | Pass: a diverged replay is named, never served |
| VII Provenance, privacy | Pass: the fingerprint holds no text; the field list is documented |

Post-design re-check: pass.

## Design

1. **include/midigenesis/ai/audit.h**
   - Add `kRequestHashVersion = 2`.
   - `requestHash(r)` stays version 1, with a comment naming its other users. Add a new
     `requestHash(r, int version)`.
   - `AuditRecord::requestHashVersion` (default `kRequestHashVersion`).
   - `kAuditRecordFields` gains `request_hash_version` after `request_hash`.
2. **src/ai/consent/audit.cpp**
   - `requestHash(r, version)`: version 2 adds `tool_calls` [{id, input, name}] and `tool_results`
     [{content, error, for}] to a turn, only when that turn has them.
   - `requestHash(r)` returns `requestHash(r, 1)`.
   - `auditToJson` writes `request_hash_version`.
   - `auditFromJson`: an absent field reads as 1; a value that is not the integer 1 or 2 fails with `audit.format`,
     naming the record.
   - The RecordingProvider record (line 371) stores version 2.
   - The record also stores `request_hash_v1` (the version-1 value, FR-008), written always and read as empty when
     absent.
   - `ReplayProvider::send` (line 425) compares with `requestHash(req, rec.requestHashVersion)`. On a difference the
     message names the cause: only a tool call or result (version-1 values equal; a fresh id or revision causes this),
     or the prompt, text, model or tools. Both keep "request hash mismatch, fingerprint version V", the substring an
     existing check reads.
   - Change of 2026-12-23 (FR-008): `ReplayProvider` already knows whether it served a redacted answer (`altered_`, from
     the record's `redaction_altered`). When it did, both messages say that an earlier answer was redacted when the session
     was recorded and that the request can differ even if the song is unchanged; the cause of the new id or revision is left
     out. The comparison itself is unchanged: such a replay still stops.
3. **docs/guides/privacy-security.md** "Recorded fields": add `request_hash_version` to the `kAuditRecordFields` row,
   with one sentence on versions 1 and 2.

## Tests and planted faults

- **AC-1** (`core.mg4170_replay_tool_results`):
  - The test builds the same first request `studio role run bass_specialist` builds:
    - model `studio-cli`, 256 tokens, the role's system text, the task, and the role's tools from `buildRoleClientTools`;
    - loop options: 4 turns, correlation `studio-role-run`, final turn without tools.
  - It runs one tool loop through RecordingProvider over a scripted model that answers `song_read`, then "done". It
    writes the audit with its transcript.
  - Then:
    1. `studio role run ... --provider replay:<audit>` on the same song exits 0 with 0 proposals. This is the
       positive control, and it also catches drift from the role run's request.
    2. One note of the song is changed through the service. The same command exits 10 with
       `studio.provider.replay_diverged`, the message names fingerprint version 2, and main is unchanged.
  - Planted fault: version 2 written as role and text only. Step 2 then exits 0 and the test fails.
- **AC-1 core** (`core.provider_ops`): version-2 fingerprints differ for:
  - a tool result's content;
  - its error flag;
  - its call id;
  - a tool call's input and its id.

  A replay with a changed tool result is refused.
- **FR-008 after a redacted answer** (SC-007):
  - `test_audit` divergenceAfterRedactionNamesTheRedaction: three redacted recordings and one without redaction; the
    version-1 form of the two tool-call recordings still replays to its end;
  - `core.mg4170_replay_tool_results` step 4: `studio role run --provider replay:` on the unchanged song, for a session
    whose tool call held an invented password.
  - Planted fault: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4170-tool-blamed-after-redaction.patch.
- **AC-2 core**:
  - a new record carries 2 and the JSON writes 2;
  - an audit JSON whose record has no field reads as 1, and its replay matches the version-1 fingerprint of a tool
    request (planted fault: absent read as 2, which diverges and fails);
  - `request_hash_version` 3 or "2" fails with `audit.format`.
- **AC-3 core**:
  - for `request()` (no tools), `requestHash(r, 2) == requestHash(r, 1) == requestHash(r)`;
  - the existing replay and divergence steps are unchanged;
  - the record field set still equals `kAuditRecordFields` (the existing step).

## Project Structure

### Documentation (this feature)

```text
specs/4170-mg-4170-replay-sees-tool-results/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/request-fingerprint.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/audit.h                       # version constant, overload, record field, field list
src/ai/consent/audit.cpp                             # fingerprint v2, read/write, record, replay compare
docs/guides/privacy-security.md                      # Recorded fields row
tests/core_standalone/provider_ops_check.cpp         # core steps
tests/cli/studio/roles/replay_tool_results_check.cpp # user's way (new)
tests/unit/test_audit.cpp                            # FR-008 after a redacted answer
docs/guides/ai-composer.md, docs/cli/README.md       # a redacted recording can stop a replay
tests/cli/studio/roles/roles.cmake                   # registers core.mg4170_replay_tool_results
```

**Structure Decision**: existing modules only.

## Complexity Tracking

None.
