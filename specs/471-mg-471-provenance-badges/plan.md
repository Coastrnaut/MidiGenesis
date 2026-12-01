# Implementation Plan: MG-471 Provenance badges

**Branch**: `worktree-agent-a0a1c2bec0e2554d8` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Honest authorship badges from durable records, reusing the MG-455 proposal-detail provenance model (provider profile,
model label, mock flag and the provider audit rows linked to the result) instead of a second lookup. The detail keeps
its linked audit rows as structured records (additive field); a pure badge function maps detail + rows (or a version
author label) to one of nine kinds with the recorded model and version. Task cards (MG-468) and proposal-marker
details (MG-470) carry the badge text; a small Qt label shows a badge with token colour.

Core (Qt-free, module `orchestration`):
- `include/midigenesis/orchestration/proposal_detail.h` / `src/orchestration/proposal_detail.cpp` (MG-455, additive):
  `ProposalDetail::auditRecords` - the linked rows already collected for the `audit` text lines (seam reported).
- `include/midigenesis/orchestration/provenance_badges.h`, `src/orchestration/provenance_badges.cpp`: `AuthorKind`,
  `authorKindWord`, `ProvenanceBadge{kind, role, model, version, profile, evidence, realModel(), text(), shortText()}`,
  `badgeForCandidate(detail)` (replay > mock > algorithmic > Claude / Qwen / local model / unknown provider),
  `badgeForRevisionAuthor(author)`, `splitModelVersion(label)`, `candidateBadge(service, recordHash)`.
- `role_task_cards`: `TaskLastResult::badge` filled by `roleTaskCardsFor` (one `candidateBadge` per newest candidate);
  card text shows it on the last-result line.
- `agent_viz.cpp`: cues for the nine author kinds (person, Claude, Qwen, local model, algorithmic, mock, replay,
  unknown provider, system).

Qt (mg_gui): `src/gui/provenance_badge_label.{h,cpp}`: `ProvenanceBadgeLabel(QWidget*)` with `setBadge(badge)`; text =
badge text, colour = cue token of the kind (theme from the palette), accessible name = badge text.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets in the GUI only.
**Primary Dependencies**: MG-455 proposal detail, MG-490 provider audit rows, MG-180 replay naming, MG-363 candidates,
MG-468 cards, MG-470 marker details.
**Storage**: none new; reads only.
**Testing**: `core.agentviz_provenance_badges` (memory store: offline, Claude, Qwen, other local model, mock with a
model label, replay with a model label, conflicting rows, version authors; text never names a model for mock/replay;
zero writes); `test_provenance_badge_label` (label text, colour token, accessible name); `core.proposal_detail`
regression; MG-468 core check extended for the badge on the last-result line.
**Constraints**: zero writes; no network; mock/replay never a model.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Mocks never real models | Pass (replay and mock win over every row; no model text for them) |
| VI Honest claims | Pass (unknown provider / model not recorded) |
| VII Privacy | Pass (labels and opaque profile ids only) |

## Project Structure

```text
include/midigenesis/orchestration/{provenance_badges,proposal_detail,role_task_cards}.h
src/orchestration/{provenance_badges,proposal_detail,role_task_cards,agent_viz}.cpp
src/gui/provenance_badge_label.{h,cpp}
tests/core_standalone/agentviz_provenance_badges_check.cpp, tests/gui/test_provenance_badge_label.cpp, tests/agentviz.cmake
docs/round3/research/mg-471-provenance-badges.md; source S845 (reused S842, S624)
```

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|---|---|---|
| Additive field in MG-455's ProposalDetail | reuse the one linked-audit lookup as instructed | duplicating the lookup in the badge code |
