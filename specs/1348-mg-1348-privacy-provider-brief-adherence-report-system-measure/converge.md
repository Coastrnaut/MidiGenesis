# Outside converge: MG-1348

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps** (2, both low)

Entry point: `midigenesis studio role run <role> --task T --provider P --max-turns N --dry-run [--session S] [--prices JSON] [--json]`
(row "role run", src/mcp/studio/studio_roles.cpp:549; CLI parameters src/cli/studio/studio_core.cpp:1044-1045; the same row is the MCP
studio tool) -> `cmdRoleRun` studio_roles.cpp:266 (max turns from `--max-turns`, :296-300) -> dry-run branch :367 -> `priceBlock` :369 ->
:224 -> `worstCaseBlock` :199 (no session :232; with session :257). Fixed sentence `kRoleRunUpperBound` :192. Output: emit()
src/cli/studio/studio_core.cpp:712 (JSON :724-748; text mode dumps the same result JSON :751-753).

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 worst_case calls/tokens/cost | studio_roles.cpp:266 -> :367 -> :369 -> :224 -> :199-205 | backlog.cap_0062.ac01_price_role_call_real_limit_dry_run (tier_gate, Passed) | - | met |
| FR-002 upper_bound always present, also text output | :206 set unconditionally; text output :751-753 dumps it | same test (Passed); checks the exact sentence with and without a session (roles_check.cpp:473/487/495), but always with `--json` (roles_check.cpp:172) | "Upper bound: output tokens and the output part of the cost ... later turns add tool results." exact text checked in JSON only | gap (low): text output not checked |
| FR-003 covered/dimension advice; admission unchanged | :210-221; admission from ledger.check :245-262 untouched | same test (Passed) | - | met |
| FR-004 limits from the command | maxTurns from --max-turns :296-300; reservation from the real request (toolLoopRequest) :369 | same test, turns 2/3/8 (Passed) | - | met |
| FR-005 offline/mock only, no spend | dry-run returns before any send (:367) | same test (attempts unchanged); Passed | - | met |
| FR-006 test + planted fault | - | same test; plants W1 (no upper-bound line) and W2 (calls without final turn) red (group-logs/g1/plant-1348-W*.log) | - | met |
| SC-001 3/4/9 calls | as FR-001 | same test (Passed) | - | met |
| SC-002 line in 100%, plant fails | as FR-002 | same test; plant W1 red | - | met (JSON) |
| SC-003 0 requests | as FR-005 | same test (Passed) | - | met |
| T005 schema + interface index | output schema has worst_case (studio_roles.cpp:576-579) | tests/resources/generated/reference/interfaces/interface-index.json has 0 `worst_case` (T005 open) | - | gap (low): interface index not regenerated |

Gaps: 2 (low). Money: the worst case is spend advice; it is reached and tested from the real command; no money gap beyond the unchecked
text-mode output.
