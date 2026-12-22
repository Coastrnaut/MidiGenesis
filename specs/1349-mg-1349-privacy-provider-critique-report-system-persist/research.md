# Research: MG-1349

## R1 Which schemas are in scope
- Decision: the reply schema of `criticDiffRequest` (src/orchestration/prompt_kit.cpp:804, used by
  src/orchestration/independent_critic.cpp:189 and tests/tools/real_validation.cpp:8048), and the input schemas of the
  critique tools from `critiqueClientTools` (src/orchestration/durable_critique.cpp:487, offered by
  src/orchestration/full_song_workflow.cpp:659). The published `critiqueJsonSchema()` (src/evolution/critic_guided.cpp:226)
  is listed validation-only: no send path uses it as `outputSchema` (search of src/ for `critiqueJsonSchema`: only its
  definition; tests/unit/test_critic_guided.cpp:128 checks its keywords).
- Rationale: these are the schemas whose replies become persisted critique reports (critic diff, critique rounds).
- Alternatives: every schema sent by any role (roleResultSchema, plan schemas): covered by
  tests/unit/test_result_ingestion.cpp:182, tests/core_standalone/mg2216_claims_check.cpp:94 and structured tests; out of
  scope (spec Assumptions).

## R2 Getting criticDiffSchema without exposing it
- Decision: read `criticDiffRequest("", "", {}, {}, "", 1).outputSchema` in the list function; the file-local builder
  stays private.
- Rationale: the list then follows whatever the request builder really sends.

## R3 Tool schemas without a song
- Decision: `critiqueClientTools(CritiqueToolContext{&kEmpty, nullptr})` with a static empty Composition, as
  tests/tools/real_validation.cpp:5609 does; handlers are never invoked. Entry names `critique.tool.<tool name>`.
- Tool-name match: the test compares the set of `definition.name` values with the list's tool entries; a tool added to
  the critique tool set without a list entry fails `critic_schema.unlisted`.

## R4 Finding format
- Decision: `<name>:<path>: <reason>` where `<path>` and `<reason>` come from ProviderSchemaReport.problems
  (`"<path>: <reason>"`, "/" for the root, `/changes` for the critic diff's change list, `(#/$defs/..)` inside references).

## R5 Planted defects
- Decision: in memory copies: critic.mgl_diff with `maxItems: 3` on `/changes` (the 2026-12-03 real-run refusal);
  critique.tool.evaluate_diagnose with `minimum: 1` on its first property; a schema with 25 optional properties
  (kMaxOptionalParameters is 24). Each must produce a finding containing its name and path or limit text.

## R6 Step-skipped proof
- Decision: the check function takes the step as a parameter (`std::function<ProviderSchemaReport(const Json&)>`); the test
  runs the planted critic.mgl_diff once with `checkProviderSchema` (finding required) and once with a step that returns an
  ok report (0 findings required, printed as `step skipped: planted keyword not reported`). The pass line needs both.
- Alternatives: a build flag to disable the step (would change product builds, rejected).
