# Contract: critic schema list and limit test (MG-1349)

## Library (mg_core, Qt-free)
`include/midigenesis/orchestration/critic_schemas.h`:
- `struct CriticSchemaEntry { std::string name; std::string role; bool sent; Json schema; };`
- `std::vector<CriticSchemaEntry> criticProviderSchemas();` read-only; builds requests and tools, sends nothing, calls no
  tool handler.
- `std::vector<std::string> criticSchemaFindings(const std::vector<CriticSchemaEntry>& entries,
  const std::function<ai::ProviderSchemaReport(const Json&)>& step);` one `<name>:<path>: <reason>` per problem of every
  sent entry; validation-only entries are skipped.

## Test
`mg_core_tests critic_schema_limit_check` (no arguments), CTest name
`backlog.cap_0063.ac01_keep_critic_schema_within_provider_l`.

| Part | Requirement |
|------|-------------|
| real list | 0 findings with `ai::checkProviderSchema`; tool names of critiqueClientTools == list tool entries |
| planted reply | `critic.mgl_diff:/changes: 'maxItems' ...` reported |
| planted tool | `critique.tool.evaluate_diagnose:/<property>: 'minimum' ...` reported |
| planted size | `<name>:/: 25 optional parameters exceed the limit of 24` reported |
| step skipped | planted reply with an accept-all step: 0 findings, line `step skipped: planted keyword not reported` |

Pass line `critic_schema_limit_check: OK` only when every part holds; otherwise the failing code
(`critic_schema.limit|unlisted|planted_missed|step_not_proven`) and exit 1.

## Unchanged
Send paths (structured.cpp:336, toolloop.cpp:46/:54), the schemas themselves, the durable critique records.
No outbound connection.
