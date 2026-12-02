# Data model: Role tool sets and tool-use prompting

## RoleToolKind
`planning | generation | analysis | offline`. Derived from the role id (table in role_tools.cpp); offline iff the role
never consults a provider.

## RoleToolEntry (v2)
| Field | Type | Rule |
|---|---|---|
| tool | string | MCP-style name (`song.notes`, `melody.motif`) |
| cls | read / analyze / propose | Registry entries equal the registry admission; Song entries equal the song tool spec |
| optional | list of names | Registry only: optional parameters offered |
| source | registry / song | |
| availability | both / workspace / session | registry `song.*` = workspace; `song.propose_change` = session |

## RoleToolSet
`role`, `tools` (≤ 16). Rules: unique names; offline roles empty; provider roles contain `song.check_draft` and a read
tool; propose entries iff planning/generation kind; per binding ≤ 20 strict tools, ≤ 24 optional, ≤ 16 union params.
Version `kRoleToolSetVersion = 2`; JSON `mg.role.tools/1` adds `kind` per role and `source`/`availability` per tool.

## SongToolTarget
`snapshot` (immutable session snapshot), `answerSchema` (optional role output schema), `propose` sink (null = not
offered), `role`.

## ProposedChange
`kind` (transaction | plan), `transaction` or `plan`, `reason` (1..500 bytes), `footprint` (from dry run). Sink result
is a receipt `{staged:true, id, footprint}` or a refusal text.

## RoleToolPolicy
`enabled` (default true), `disabledRoles` (set), `maxTurnsPerRole` (default 4, 2..8), `registryTool` (resolver),
`runner` (ToolLoopRunner; null = in-memory loop), `durableLabel` (string for the run log).

## RoleToolSession
Per role step: role, kind, snapshot, policy; outputs `proposals` (ChangeRequest + summary, in call order), `calls`
(tool names), `toolCallsExecuted`.

## Provenance (extended)
`toolCalls` (int), `toolLoop` (bool), `durable` (bool). JSON adds `tool_calls`, `tool_loop`.
