# Implementation Plan: MG-455 Proposal detail

**Branch**: `455-mg-455-proposal-detail` (worktree branch `worktree-agent-aa5f99a4c8f0de530`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free detail read model and rationale record in `mg_core` (`include/midigenesis/orchestration/proposal_detail.h`,
`src/orchestration/proposal_detail.cpp`). `proposalDetail(song, recordHash)` loads the MG-363 candidate (record, patch
and version hash-verified), the base version, the role profile title, computes per-note changes by stable id with bar
and beat from the base/candidate time maps, the exact changed region, base/candidate measures from the stored
evaluation (unknown kept absent), stale state (record branch or main head vs base token) and linked MG-490 audit rows
(by candidate record, patch, version content and result hashes). `recordCandidateRationale` stores the validated
summary and findings (`mg.candidate.rationale/1`, blob kind candidate, event `candidate.rationale`, subject = task;
idempotent; a different second one refused). The text uses fixed headings: "Summary supplied with the result" plus the
disclaimer, never reasoning wording. The undocked Qt `ProposalDetailPanel` shows header, rationale, change and measure
tables and the full text.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-363 candidate store; MG-362 `Finding`, limits (`kMaxSummaryBytes`, `kMaxFindings`,
`kMaxFindingBytes`); MG-218 role profiles; MG-490 audit rows (`providerAuditForResult`); time map.

**Storage**: blob + event (no migration).

**Testing**: `core.proposal_detail` (Qt-free): field oracle on the shared mode fixture (added Bass note bar 1 beat 3,
ticks 960-1440), no-summary text, rationale validation/idempotency/refusal/read-only, disclaimer present and reasoning
phrases absent, a linked mock audit row, stale after a manual edit, modified and removed notes before -> after, viewing
stores nothing. `test_proposal_detail_panel` (offscreen).

**Constraints**: Qt-free, no network, never reads transcripts.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| V Test-first | Pass. |
| VI Honest claims (mocks never real models; measures not quality) | Pass: mock and native labels; measures labelled estimates. |
| VII Provenance | Pass: S813 registered. |
| Studio 2.0 (no raw private reasoning; structured output only) | Pass. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/proposal_detail.h, src/orchestration/proposal_detail.cpp
src/gui/proposal_detail_panel.{h,cpp}
tests/core_standalone/proposal_detail_check.cpp, tests/composer_review.cmake, tests/gui/test_proposal_detail_panel.cpp
docs/round3/research/mg-455-proposal-detail.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Reads use one snapshot per lookup; recording is one store transaction with the existence check inside it.

## Divergence note

The provider pipeline does not yet record rationales or link audit rows to candidate blobs automatically; this feature
provides `recordCandidateRationale` and reads any linked rows. Wiring the ingestion path to call it is a seam for the
lead (MG-462/466 composer journey).

## Complexity Tracking

None.
