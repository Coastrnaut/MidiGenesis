# Contract: registry refusals and check program (MG-2961)

Registration (`ToolRegistry::add`), additions to MG-183:

| Input | Refusal code |
|-------|--------------|
| name with a code-execution segment (e.g. `song.eval`, `py-script.read`) | `mcp.registry.forbidden_name` |
| capability with a code-execution segment (e.g. `script.run`) | `mcp.registry.forbidden_capability` |

Unchanged: all MG-183 codes and limits (title 1..80 bytes, description 1..1024 bytes: `mcp.registry.bad_text`).

Check program `mg_core_tests forbidden_capability_check <mode>`:

- `code`: prints `forbidden_capability_check: OK code (15 names, 15 capabilities refused; 3 legal names kept; size limits 2/2)`.
- `shipped`: prints `forbidden_capability_check: OK shipped (4 registries, <n> tools, 0 findings; merge tools only under the grant; <r> roles <= 20)`.
- `planted`: prints `forbidden_capability_check: OK planted (2/2 caught)`.
- Any failure prints `forbidden_capability_check: FAIL <reason>` and exits 1.

CTest: `backlog.mg_2961.ac01_code_tools_refused`, `backlog.mg_2961.ac01_shipped_registries_clean`,
`backlog.mg_2961.ac01_planted`, each with its OK line as PASS_REGULAR_EXPRESSION.
