# Data Model: GEN adapter a, G1 census and G2 caps

## Census (schema `mg.gen.census/1`)

One JSON document per study build and arm settings, written to `--out` (default name `gen-census.json`). Keys sorted,
compact, LF; no timestamps, no paths, no prompt text, so two runs on the same build and settings are byte-equal.

| Field | Type | Rule |
|---|---|---|
| `schema` | string | `mg.gen.census/1` |
| `binary_sha256` | hex | sha256 of the running executable (FR-004) |
| `settings` | object | the arm settings the census was taken with: variant, tool subset id, `tool_turns`, `tool_result_bytes`, `request_bytes`, model id |
| `caps` | object | `tools_per_role` 16, `strict_tools` 20, `optional_parameters` 24, `union_parameters` 16, `result_bytes`, `request_bytes`, `turn_bound` |
| `entries` | array | one per (role, stage), sorted by role then stage |
| `not_offerable` | array | tools that cannot be projected or collide by name: role, stage, name, reason |
| `failed_conditions` | array | each cap or offerability failure: code, limit, count, role, stage |
| `census_sha256` | hex | sha256 of the canonical document without this field (FR-004) |

### Entry (role, stage)

| Field | Rule |
|---|---|
| `role`, `stage` | role id; stage `draft`, `repair` or `critique` |
| `counts` | `tools`, `strict_tools`, `optional_parameters`, `union_parameters`, `request_bytes` of the serialized census request |
| `tools` | array of Tool rows, in request order |

### Tool row

| Field | Rule |
|---|---|
| `name` | provider tool name as serialized |
| `source` | `registry`, `core_song_tool` or `harness` |
| `handler_entry` | MCP name or harness entry name |
| `behaviour_version` | integer |
| `projected_schema_sha256` | sha256 of the `input_schema` bytes in the serialized body (FR-002) |
| `description_sha256` | sha256 of the UTF-8 description as serialized |
| `handler_digest` | sha256(`source\thandler_entry\tbehaviour_version\n`) (FR-003) |
| `side_effect` | `read`, `analyze` or `propose` (registry class) |
| `snapshot_read` | `draft_branch`, `base`, `stateless` or `workspace_session` |
| `required_parameters`, `optional_parameters`, `union_parameters` | counts from `ai::checkProviderSchema` on the serialized schema |

## GenCaps

`toolsPerRole` 16, `strictTools` 20, `optionalParameters` 24, `unionParameters` 16 (constants, from
`orch::kMaxRoleTools`, `ai::kMaxStrictTools`, `ai::kMaxOptionalParameters`, `ai::kMaxUnionParameters`);
`resultBytes` (1024..65536, default 16384); `requestBytes` (MG-1127); `turnBound` N (MG-1133 `--tool-turns`).

## Refusal (ProviderFailure)

| Code | When | Message fields |
|---|---|---|
| `gen.cap_exceeded` | a count over a cap on the serialized request | limit name, count, cap, role, stage |
| `gen.turn_bound` | request N + 1 in one attempt | N, attempt |
| MG-1127 request-byte code | body longer than the bound | size, bound |
| `gen.result_too_large` | tool result content over the result bound (sent to the model as is_error) | size, bound |
| `gen.quiet_window` | the marker file `.claude/worktrees/build-tokens/quiet-window` exists in the main checkout (test override `MG_QUIET_WINDOW`) | marker path |
| `gen.protected_path` | `--out` or executable under a protected root listed in the marker file or `protected-roots.txt` (test override `MG_PROTECTED_ROOTS`) | which path |

## State

`GenRequestGate`: `requestIndex` per attempt (reset by `beginAttempt()`); refusals do not set the wire guard's
`halted` flag themselves; the fullsong run maps a cap refusal before the first send to exit 7 (FR-006).
