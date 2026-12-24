# Converge (first look, the group 4 builder): MG-1349

Date: 2026-12-24. Commit: 5ae0ef074e (build-4.log; tests in group-logs/g4/test-all-1.log, 87 of 87 passed). Outcome: no gap found at this look. The converge that counts is the outside reader's (group brief 5b).

The schemas are the ones the product sends: the critic diff reply schema of `studio critique run` (criticDiffRequest
src/orchestration/prompt_kit.cpp:854, sent by src/orchestration/independent_critic.cpp:189) and the critique tools of the
full-song workflow (critiqueClientTools src/orchestration/durable_critique.cpp:702, offered by
src/orchestration/full_song_workflow.cpp:787). The list and the check are src/orchestration/critic_schemas.cpp:12-35; the
check is a gate guard, not a person's command (as the spec asks: a test fails when a sent schema leaves the provider's
limits). T = tests/core_standalone/critic_schema_limit_check.cpp, registered tests/privacy_provider.cmake as
backlog.cap_0063.ac01_keep_critic_schema_within_provider_l.

| Item | (a) Code, and the product caller of what it checks | (b) Gate test (result, log) | Gap |
|---|---|---|---|
| FR-001 one list | critic_schemas.cpp:12-25 (critic.mgl_diff, critique.tool.*, critique.report.v1 not sent) | backlog.cap_0063.ac01 (T:94) pass | none |
| FR-002 every sent schema through the provider check | critic_schemas.cpp:27-35 with ai::checkProviderSchema | backlog.cap_0063.ac01 (T real part) pass | none |
| FR-003 failure names schema and path | critic_schemas.cpp:32 `<name>:<path>: <reason>` | backlog.cap_0063.ac01 (T:128-131) pass | none |
| FR-004 unlisted tool fails | T compares critiqueClientTools names with the list | backlog.cap_0063.ac01 pass; plant planted-1349-tool-unlisted.patch red (B01-red.log) | none |
| FR-005 planted keyword fails | T:97-131 (maxItems, minimum, 25 optional, recursive $ref) | backlog.cap_0063.ac01 pass | none |
| FR-006 step skipped gives no finding | T:136-141 | backlog.cap_0063.ac01 pass; plant planted-1349-check-step-skipped.patch red (B02b-red.log; the patch was corrected to compile: its unused parameter failed /WX) | none |
| FR-007 no send path changed | the diff touches no send file (T009) | core.prompt_kit, core.durable_critique_standalone, core.mgl_schema_provider pass | none |
| FR-008 no connection, no model | T builds requests and tools only | backlog.cap_0063.ac01 | none |
| SC-001..SC-004 | as FR-002, FR-005, FR-006, FR-007 | as above | none |
