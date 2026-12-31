# Quickstart: check MG-4950

Build with the preset `agent-ninja-release`: targets `mg_core_tests` and `mg_studio_tests`.

| Test | Shows |
|---|---|
| `core.role_tool_use` | with one allowance left, the request goes without tools and gives the answer; with two, the tools are offered; a reply without usage counts whole; a saved tool call still runs |
| `backlog.mg_4950.ac01` | the same through the session window, with a stand-in for the provider |
| `backlog.mg_4554.ac01`, `core.role_tool_loop_resume`, `core.final_turn`, `ai.toolloop_truncated_code`, `ai.plan_loop_stops_on_valid`, `backlog.cap_0404.ac01_calls_per_turn_option`, `core.parallel_roles_standalone` | what must stay as it is |
| `test_composer_session`, `test_composer_role_tools`, `test_composer_resume_run` | the session window as a whole |

Run them with `ctest --preset agent-ninja-release -j 8 --timeout 900 -R '<names>'`. No test sends anything to a provider.

Then put each planted fault of [plan.md](plan.md) in and run the named test again: it must turn red. The rules are in [contracts/tool-round-rule.md](contracts/tool-round-rule.md).
