# Research: MG-1213

## R1 What to digest
- Decision: `toolDefinitionJson(def).dump()` (MG-1210 helper; keys description, inputSchema, name, sorted) hashed with
  `sha256Hex`. The bridge listing entry is projected to the same three keys before hashing.
- Rationale: the same projection the bridge serves, so equal digests mean the CLI saw byte-equal definitions.

## R2 Session-start list
- Decision: an optional list of names (from the stream `system/init` `tools` array, MG-1212). Expected = `cliToolName(t)`
  for every bridge tool. Anything else is `cli_unexpected`.
- Alternatives: allow-listing harmless built-ins; rejected (the rule is no shell/file/network tools at all).

## R3 Role coverage in tests
- Decision: for each `orch::builtinRoleProfiles()` role with a tool set, `RoleToolSession(role, snapshot, policy with
  mcp::registryToolResolver(mcp::inAppRegistry()))`; roles without tools give an empty set (census passes with 0).
