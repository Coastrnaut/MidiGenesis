# Implementation Plan: MG-505 Revision request

**Branch**: `505-mg-505-revision-request` (worktree branch `worktree-agent-a3ec55a21e8212cf4`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free revision requests in `mg_core` (`include/midigenesis/orchestration/revision_request.h`,
`src/orchestration/revision_request.cpp`) on top of MG-456 inline correction. `previewRevisionPayload` builds the
minimized payload `mg.revision.payload/1`: the MG-453 `instructionPayload` of the region on the parent's music (in-scope
notes and context only), the request text, and - only when included - the latest MG-503 annotation note and the reasons
of active MG-504 choices that name the candidate; bytes, size and SHA-256. `saveRevisionRequest` (person only; route
checks: offline needs exactly one typed edit (native or exact patch) and a valid amount, provider needs a valid
non-offline profile and no edit) first stores the MG-456 correction request (region instruction + text), then one
`revision.request` event {correction, parent, route, text, region, profile, model, mock, payloadHash, included, edit}.
`applyOfflineRevision` builds the edit on the parent's music and calls `storeCorrectionCandidate` (region on the
parent, task scope and locks on the base, not equal to parent; child of the same task/base with a lineage link), then
records one `revision.result` {stored|refused, child, code}. Provider route: `beginRevisionDispatch` (person only)
refuses an outcome-carrying request, an uncertain request without `acknowledgeCharged`, missing consent, a paused /
cancelled / completed session (task row -> `loadSessionFrom`), and a payload whose fingerprint differs from the saved
one; then appends `revision.dispatch` and returns the exact payload for the host's provider path.
`finishRevisionDispatch` accepts only the open dispatch, ingests the role result on the parent's music
(`ingestRoleResultJson`, region scope), stores the child through `storeCorrectionCandidate` with the provider profile,
model label and mock flag, and records one `revision.result` (stored, refused with the first issue code, failed with the
reply's error code). `revisionRequests` / `loadRevisionRequest` replay records (dispatch without result = uncertain).
Storage failures record nothing (retry later). The undocked Qt `RevisionRequestPanel` drives both routes; its send uses
a host-supplied sender (provider factory) and a host consent check; without a sender the provider route is unavailable.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets.

**Primary Dependencies**: MG-456 (`requestCorrection`, `nativeCorrectionPatch`, `storeCorrectionCandidate`,
`lineageChain`), MG-453 (`instructionPayload`), MG-362 (`ingestRoleResultJson`, `notePatchToJson/FromJson`), MG-363,
MG-359 (`loadSessionFrom`), MG-503/MG-504 readers, `isValidProviderProfileId`, `sha256Hex`.

**Storage**: events (+ the MG-456 instruction blob); no migration.

**Testing**: `core.revision_request` (Qt-free) with a locked bar-1 root: refusal tables (actor, text, key-shaped text,
region, edit counts, zero amount, offline profile, provider edit); saved-before-applied; offline child with same task and
base, parent byte-identical, lineage chain, main unchanged; refused offline edit (locked) records a refused outcome with
no child; payload minimization (no personal text unless included; only bar-1 notes); consent, paused session and
changed-payload refusals with no dispatch record; dispatch record before the reply; uncertain after reopen and no resend
without acknowledgement; stale dispatch refused; reply outside the region refused; valid scripted reply stores a
mock-labelled provider child; failed reply recorded; reopen lists all; read-only refusals; no provider attempt rows.
`test_revision_request_panel` (offscreen): typed edit by keyboard creates a child; preview shows included items only when
ticked; provider send with a scripted sender and consent stores a child; declined consent sends nothing.

**Constraints**: Qt-free, no network; scripted replies only.

## Constitution Check

| Principle | Status |
|---|---|
| II/III Core offline; provider calls only through the transport layer | Pass: this module never connects; the host's factory sends. |
| IV Locks fail closed | Pass: MG-456 checks on parent and base. |
| V Test-first | Pass. |
| VII Data minimization, local personal data | Pass: minimized payload, explicit inclusion. |
| Studio 2.0 (save prompts before requests, no auto-resend of uncertain requests) | Pass. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/revision_request.h, src/orchestration/revision_request.cpp
src/gui/revision_request_panel.{h,cpp}
tests/core_standalone/revision_request_check.cpp, tests/candidate_feedback.cmake, tests/gui/test_revision_request_panel.cpp
docs/round3/research/mg-505-revision-request.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Each record is one store transaction (correction request, revision record, dispatch, result; the child uses the MG-363
transaction then the lineage transaction). The provider call happens outside any transaction, between
`beginRevisionDispatch` and `finishRevisionDispatch`, on the host's worker; store access stays on the owning thread.
A crash after the dispatch record leaves an uncertain request; a crash between child and result leaves a stored child
without a result record (the request then shows uncertain/saved; a repeat returns the same child idempotently).

## Complexity Tracking

None.
