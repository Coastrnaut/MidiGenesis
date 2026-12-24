# Outside converge: MG-1970

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (1)

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 invisible code point in title refused | `studio plan apply` row studio_plan.cpp:562 -> cmdPlanApply :392 -> ws::compilePlan :434 -> plan_bridge.cpp:148-162 (nameFindings, ws.plan.name before compiledEnvelope :163); also studio window gui/document.cpp:1061; finder src/mgl/name_rules.cpp | mgl.name_validation; tier_gate; Passed (name_validation_check.cpp:85-86, parent-same-title case) | "U+200B ZERO WIDTH SPACE at column 6" in the refusal; checked (:86) | no |
| FR-002 reserved name refused by name and kind | `studio plan apply` row studio_plan.cpp:562 -> cmdPlanApply :392 -> ws::compilePlan :434 -> plan_bridge.cpp:148-162 (nameFindings, ws.plan.name before compiledEnvelope :163); also studio window gui/document.cpp:1061; walk name_rules.cpp:188-192 covers track, section, theme, phrase, harmony | mgl.name_validation; tier_gate; Passed (:128, :142-168 track/section/theme/phrase/harmony, JSON id:3) | "track name SECTION is a reserved MGL word"; checked (:128) | yes (partial): "patch" is not walked or tested; PatchStmt (ast.h:308) has no own name, so the spec's patch kind has no implementation and no note |
| FR-003 refused commit leaves song unchanged | `studio plan apply` row studio_plan.cpp:562 -> cmdPlanApply :392 -> ws::compilePlan :434 -> plan_bridge.cpp:148-162 (nameFindings, ws.plan.name before compiledEnvelope :163); also studio window gui/document.cpp:1061 (refusal before compiledEnvelope) | mgl.name_validation; tier_gate; Passed (events and head token unchanged :60-77) | "the plan was not stored: ..." prefix (plan_bridge.cpp:159); not checked on its own | no |
| FR-004 read reports warnings, load unchanged | `midigenesis mgl validate` mgl_cli.cpp:1484 -> cmdValidate -> mgl::checkPlan :395 -> editor.cpp:404 (nameDiagnostics as warnings) | mgl.name_validation; tier_gate; Passed (:90-92 checkPlan ok with one warning) | - | no |
| FR-005 fix for invisible, hint only for reserved | `midigenesis mgl validate` mgl_cli.cpp:1484 -> cmdValidate -> mgl::checkPlan :395 -> editor.cpp:404 (nameDiagnostics as warnings) -> fixits.cpp:638 fixInvisibleTitle | mgl.name_validation; tier_gate; Passed (:93-97 fix deletes the code point) | - | no |
| FR-006 codes registered | diagnostic_registry.cpp:206-207 | mgl.name_validation; tier_gate; Passed (uses kNameInvisibleCode/kNameReservedCode); registry consistency tests | "invisible code point" / "reserved name" wording | no |
| FR-007 parse unchanged, corpus unchanged | n/a (no grammar change) | core.r6_mgl_version_corpus; tier_gate; Passed; core.r6_mgl_migration_registry; tier_gate; Passed | - | no |
| FR-008 lists fixed in the contract | n/a (doc): contracts/name-rules.md; lists in name_rules.cpp | mgl.name_validation; tier_gate; Passed | - | no |
| SC-001 0 new invisible titles stored | as FR-001 | mgl.name_validation; tier_gate; Passed | - | no |
| SC-002 100% planted reserved names refused, song unchanged | as FR-002/FR-003 | mgl.name_validation; tier_gate; Passed | - | no (patch kind: see FR-002) |
| SC-003 100% corpus outcome and hash kept | as FR-007 | core.r6_mgl_version_corpus; tier_gate; Passed | - | no |

## Gaps

1. FR-002 names a "patch" entry kind; patches carry no name of their own (PatchStmt), so nothing walks or tests them.
   Either the spec's kind list is wrong or a patch rule is missing (amendment or a later id).

Notes: T011-T013 are unticked (polish runs); the gate ran the corpus tests and mgl.name_validation, all Passed.
