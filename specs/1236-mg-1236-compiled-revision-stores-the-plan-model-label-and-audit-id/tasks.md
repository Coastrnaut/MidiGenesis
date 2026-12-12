# Tasks: Compiled revision stores the plan model label and audit id (MG-1236)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-origin.md
**Tests**: required by AC-1 and AC-2 (planted failures).

## Phase 1: Setup

- [X] T001 Register `core.workspace_plan_origin` (runner mg_core_tests, PASS_REGULAR_EXPRESSION "workspace_plan_origin_check: OK") in tests/workspace/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 In include/midigenesis/workspace/service.h add `struct PlanOrigin { std::string model; std::int64_t auditId = 0; }` ("model: provider label rules (1..128 printable ASCII, no space, `@` or backslash, not starting with `sk-`)"; "auditId: int64, >= 1"), `std::optional<PlanOrigin> planOrigin` on ChangeRequest and RevisionMetadata, `Status validatePlanOrigin(const PlanOrigin&)`
- [X] T003 In src/workspace/service.cpp: refuse a planOrigin on a kind other than `mgl_compile` or an invalid one with `ws.service.plan_origin`; write `"plan_origin": {"model","audit_id"}` into the commit record only when set; accept the key in the record-key set; read it back (invalid -> ws.service.metadata "invalid plan origin")

## Phase 3: User Story 1 - compiled version names its model (P1)

- [X] T004 [US1] DocumentBridge::commitCompiled(RevisionEnvelope, baseToken, label, std::optional<PlanOrigin>) in include/midigenesis/workspace/document_bridge.h and src/workspace/document_bridge.cpp (kind mgl_compile, as the person)
- [X] T005 [US1] CompileRequest::planAuditId in include/midigenesis/workspace/plan_bridge.h; compilePlan in src/workspace/plan_bridge.cpp resolves it with ProviderAuditLog over the bridge's store before any write (`ws.plan.audit`: no row / not completed / no model) and passes the origin to the `mgl_compile` version only
- [X] T006 [P] [US1] HistoryEntry::planOrigin in include/midigenesis/workspace/history_search.h, copied from the metadata in src/workspace/history_search.cpp
- [X] T007 [US1] studio revision details and history list print `plan_model` and `plan_audit_id` when present (src/cli/studio/studio_branch.cpp); `studio plan apply --plan-audit-id N` (src/cli/studio/studio_core.cpp option, src/cli/studio/studio_plan.cpp request field and catalog schema)
- [X] T008 [US1] Core check tests/core_standalone/workspace_plan_origin_check.cpp: mock provider exchange audited (auditEntryFromExchange with a mock provider), its plan compiled with the audit id; revision metadata and HistoryIndex entry carry model and id; refusals for unknown id, a failed row and a non-compile kind with the version count unchanged; a stored record without the key reads with no origin

## Phase 4: User Story 2 - person-typed plan carries no label (P1)

- [X] T009 [US2] In the same check: after the provider compile, compile a plan with no audit id; its metadata and history entry have no plan origin (fails a recorder that copies the last label)

## Phase 5: Polish

- [X] T010 Document `--plan-audit-id`, `plan_model` and `plan_audit_id` in docs/cli/README.md (the plan apply paragraph)
- [ ] T011 Build and run `core.workspace_plan_origin`, `core.workspace_service_standalone`, the studio plan tests and `^(governance|docs)\.`

## Dependencies

T002 -> T003 -> T004 -> T005 -> T007; T006 after T002; T008, T009 after T005 and T006.

## Implementation Strategy

MVP: T002..T005 plus T008/T009 (core). CLI surface T007 next.

## Phase 6: Convergence

- [ ] T012 Show `plan_model` and `plan_audit_id` on the rows of `studio history list` when the version has a plan origin (omitted otherwise), and cover it in a studio test, per FR-006 (partial)
