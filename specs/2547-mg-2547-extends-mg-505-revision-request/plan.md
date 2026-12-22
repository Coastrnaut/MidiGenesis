# Implementation Plan: MG-2547 Keep the model credit when a candidate is promoted by merge

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Found in code: `stagePromotion` already reads the candidate version's provider label into `StagedPromotion::provider`
(src/workspace/candidate_promotion.cpp:67), but `commitPromotion` (:71) calls `DocumentBridge::promote`
(src/workspace/document_bridge.cpp:210), which builds a `ChangeRequest` of kind merge with no `provider`; and the
service refuses a provider on any kind but agent_patch and approval (src/workspace/service.cpp:558-561,
`ws.service.provider`). `acceptPartial` (:227) already passes the provider (MG-508). The stored metadata event already
has a `provider` key for every kind (service.cpp:854-872) and the reader accepts it on any kind (service.cpp:1267), so
no stored format changes.

Changes:
1. `DocumentBridge::promote` gains a last parameter `const std::optional<ProviderRef>& provider = std::nullopt` and
   sets `req.provider` (document_bridge.h:82; existing callers unchanged).
2. service.cpp:559 also allows a provider for kind merge **when the decision is promote**
   (`req.decision && req.decision->kind == DecisionKind::Promote`); every other merge still refuses it.
3. `commitPromotion` passes `staged.provider`.
4. phrase_lineage.cpp:82 already reads `meta->provider` for any step: no change (FR-004 follows).

Callers of `commitPromotion` (src/gui/document.cpp:942, src/workspace/merge_action.cpp:217) gain the credit with no edit.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core workspace · **Storage**: unchanged (existing
`provider` key of the MG-378 metadata event) · **Testing**: new program tests/core_standalone/promotion_credit_check.cpp
on mg_core_tests · **Constraints**: Qt-free, offline · **Scale/Scope**: about 1.5 h

## Constitution Check

- Single durable service, atomic validated commit: the credit is written in the same commit. PASS
- Provider labels only, never credentials: validateProviderRef unchanged. PASS
- Stored projects replay unchanged; old promote versions keep no label. PASS. Qt-free. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/workspace/document_bridge.h     # promote(..., provider = nullopt)
src/workspace/document_bridge.cpp                   # req.provider = provider
src/workspace/service.cpp                           # allow provider on merge + promote decision
src/workspace/candidate_promotion.cpp               # commitPromotion passes staged.provider
include/midigenesis/workspace/candidate_promotion.h # comment: the promoted version keeps the candidate's provider label
tests/core_standalone/promotion_credit_check.cpp    # new
tests/workspace_alternatives.cmake                  # registers backlog.r8_274.ac01
```

## Test plan

- Feature regex: `^backlog\.r8_274\.ac01$`
- Regression: `^core\.workspace_candidate_promotion_standalone$|^core\.workspace_revision_metadata_standalone$|^backlog\.mg_3048\.`
  (MG-388 promotion, MG-378 metadata, MG-3048 phrase lineage; MG-508 partial acceptance is covered inside the MG-388
  program's neighbours in tests/workspace_alternatives.cmake and is unchanged by this diff)
- Planted `planted-passed-promotion`: the test calls `DocumentBridge::promote` without a provider (the passed route)
  on a second copy of the song; its credit check must fail on that version.

## Splits

None. GUI: none (the studio history view shows the label it is given).

## Complexity Tracking

None.
