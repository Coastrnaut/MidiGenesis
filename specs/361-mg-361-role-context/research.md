# Research: MG-361 Role context

The full source notes are in [docs/round3/research/mg-361-role-context.md](../../docs/round3/research/mg-361-role-context.md). The sources are S580–S586.

## Decision 1: A curated set of at most 12 tools per role, never the whole registry

- **Rationale**: Every tool definition is billed on every request (S580). Tool selection accuracy degrades as the number of tools grows (S581, S586). Local models put the tool definitions into the prompt (S584).
- **Alternatives considered**: Offering the whole registry. Using server-side tool search, which only works for Claude.

## Decision 2: Project registry schemas to the strict subset, checking the 20/24/16 limits per role

- **Rationale**: These are the documented strict-mode limits (S582). The registry's full validation still runs inside the handler, so the projection does not loosen any check.
- **Alternatives considered**: Non-strict tools.

## Decision 3: The bridge binds identity and target; schemas carry no id or path fields

- **Rationale**: Strict mode constrains the model to the schema (S583). With no target fields in the schema, the model cannot choose a target. This avoids a confused-deputy risk.

## Decision 4: Classify tools from registry metadata and record exposed tools per task

- **Rationale**: The MCP security guidance (S585) says tool annotations are untrusted and asks for audit. The registry's side-effect class is enforced at registration (MG-183), so it is trustworthy.

## Decision 5: The only propose tool is `song.propose`

- **Rationale**: It already stores candidates on a new draft branch through the workspace service, and the service refuses agent commits to main (MG-331). It is the only candidate-write tool that works on the durable in-app workspace. The `*.apply` and `candidate.*` tools write to the stdio file workspace.

## Decision 6: Build the context from the base revision with MG-220, plus exact notes for the scope

- **Rationale**: This reuses the tested compression, which keeps every lock and reference and refuses to truncate. The task's base revision, rather than the current head, keeps the references stable and matches the provenance requirement in MG-360.
