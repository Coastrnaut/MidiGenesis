# Quickstart: MG-173 Structured outputs

```powershell
cmake --build --preset windows-msvc-debug --target test_structured test_structured_claude
ctest --preset windows-msvc-debug -R "test_structured|test_ai|test_provider_contract|test_claude_messages"
```

Expected:
- five schema-valid but semantically invalid plans fail with `structured.semantic` (plan.* reason), 0 plans, calls == attempts bound;
- a semantic failure followed by a valid plan succeeds after one repair;
- refusal / max_tokens / context exceeded / pause_turn end after 1 call;
- unsupported schemas refused with 0 calls;
- the Claude request body against the 127.0.0.1 mock carries `output_config.format.type == "json_schema"` and the plan schema.

No real network or key; real model behaviour is MG-181.
