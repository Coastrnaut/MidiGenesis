# Quickstart: MG-174 Strict tool use

```powershell
cmake --build --preset windows-msvc-debug --target test_tool_loop test_tool_use_claude
ctest --preset windows-msvc-debug -R "test_tool_loop|test_tool_use_claude|test_provider_contract|test_claude_messages|test_llm_client|test_structured"
```

Expected:
- multi-turn mock: 3 provider calls, 3 handler runs in order, final text returned, ids correlated;
- unknown tool: 0 handler runs, 1 call, `tool.unknown`;
- invalid input: `is_error` result naming the path, handler runs only for valid input;
- bounds and stop reasons stop after the documented number of calls;
- Claude bodies at the 127.0.0.1 mock: second request echoes the `tool_use` block and starts the user turn with the matching `tool_result`; tools carry `"strict": true`.

No real network or key; real behaviour is MG-181.
