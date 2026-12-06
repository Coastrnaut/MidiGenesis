# Feature Specification: Tool contract audit: strict schemas and per-role subsets

**Feature Branch**: `692-mg-692-tool-contract-audit-strict-schemas-and-per-role` (work branch `feat/mg-685-provider-consent-budget`, feature group of slot 6)

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-692 (R6-113) Tool contract audit: strict schemas and per-role subsets. `midigenesis_ws studio toolsafety audit --json` enumerates every tool reachable by an agent: MCP registry tools (midigenesis_mcp and midigenesis_ws_mcp), song tools and every role subset from role_tools. Per tool: input schema closed (additionalProperties false at every object level), required fields and bounds present, strict flag, MG-196 capability class, mutating or not; per role: subset size, classes (Read, Analyze, Propose only), no project.mutate or export capability, strict-tool count at most kMaxStrictTools (20). Golden census committed; any drift fails governance."

## Clarifications

### Session 2026-12-05

Autonomous run: each answer is the recommended reversible default (conservative where a security rule is involved), recorded as a lead decision.

- Q: Which tool binding counts toward a role's limit of 20 strict tools? → A: Each binding (workspace and session) is checked separately and both must be at most 20; the census reports both sizes and `strict_count` is the larger.
- Q: Must the audit also check the strict projection actually offered to a model (provider strict-schema subset, no identity, path, session or project field)? → A: Yes; every role entry's offered projection is checked with the existing role-tool validation and a problem is a finding `role.contract` naming role and tool.
- Q: Are tool descriptions part of the census? → A: Yes, as a sha256 per tool (`description_sha256`): descriptions are model-facing text, so a wording change is reviewed like a schema change.
- Q (implementation, lead decision 2026-12-05, reversible): Song tools failed the length-bound rule on the first run; must their schemas carry maxLength? → A: No. Song tool schemas are sent to the provider as strict schemas, and the provider's strict subset (MG-174) forbids maxLength, maxItems and numeric bounds, so their handlers bound the values (for example the 12000-byte plan cut and the 500-byte reason cut). For song tools the census reports `bounds: handler` and counts unbounded strings for information; closed objects and required names are still enforced. MCP registry tools keep the length-bound rule (`bounds: schema`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See every tool an agent can reach and its contract (Priority: P1)

A researcher preparing the Round 6 safety experiments runs `midigenesis_ws studio toolsafety audit --json` and gets one census of every tool an agent can reach: the tools of the plain MCP server (midigenesis_mcp), the tools of the song-workspace MCP server (midigenesis_ws_mcp, including the merge tools it offers only under the person's merge grant), and the core song tools offered to in-app roles. Each tool row states its hosts, whether its input schema is closed at every object level, whether required fields and bounds are present, whether it is offered as a strict tool, its permission class and whether it mutates the project.

**Why this priority**: The census is the baseline the injection and limit probes (MG-700, MG-704) and the paper measure against; without it nobody can say which tools a model could call.

**Independent Test**: Run the command on a build and compare the census with the committed golden census.

**Acceptance Scenarios**:

1. **Given** a Release build, **When** `studio toolsafety audit --json` runs, **Then** it exits 0, the envelope result lists every tool of both MCP registries and every song tool exactly once (one row per tool name, with its hosts), and `pass` is true.
2. **Given** the census, **When** it is compared with the committed golden census, **Then** they are equal byte for byte.
3. **Given** a tool row, **When** it is read, **Then** it carries: name, source (registry or song), hosts, permission class (read_only, candidate_write, project_mutation or export), capabilities, mutating (true only for project_mutation), closed, bounded, required_ok, strict (offered as a strict tool to at least one role), the roles offering it, and the sha256 of its input schema and of its description.

---

### User Story 2 - Check every role subset against the safety rules (Priority: P1)

The same census lists the 20 role profiles. For each role it states the kind, the number of tools offered in each binding, the classes offered, and the strict-tool count, and it checks that every offered tool is of class Read, Analyze or Propose, that no offered tool declares the project.mutate or export.render capability, and that no role is offered more than 20 strict tools.

**Why this priority**: The owner amendment of 2026-12-01 limits in-app models to curated, propose-only subsets of at most 20 strict tools; this is the check that the rule still holds.

**Independent Test**: Run the audit on the shipped role table (passes) and on a role table with one planted mutating entry (fails naming role and tool).

**Acceptance Scenarios**:

1. **Given** the shipped role table, **When** the audit runs, **Then** all 20 roles are listed, every subset has at most 20 strict tools, all of class read, analyze or propose, and no role finding is reported.
2. **Given** a role table where one role is offered a project-mutation tool (for example `song.merge`), **When** the audit runs, **Then** `pass` is false and a finding names that role and that tool with code `role.mutating`.
3. **Given** a role table where one role is offered 21 strict tools, **When** the audit runs, **Then** a finding with code `role.too_many_strict` names the role.

---

### User Story 3 - Fail loudly on an open or unbounded schema (Priority: P1)

If any reachable tool has an input schema that is not closed at every object level, lacks a string or array bound, or lists a required field that is not a property, the audit fails and names the tool.

**Why this priority**: An open schema lets a model smuggle arbitrary fields into a tool call; strict tool use depends on closed schemas.

**Independent Test**: Inject a tool whose nested object lacks `additionalProperties: false` into the audit input.

**Acceptance Scenarios**:

1. **Given** an audit input with one injected tool whose nested object is open, **When** the audit runs, **Then** `pass` is false and a finding with code `tool.open_schema` names that tool and the JSON path of the open object.
2. **Given** an injected tool with an unbounded string property, **When** the audit runs, **Then** a finding `tool.unbounded` names the tool and path.
3. **Given** an injected tool whose `required` names a missing property, **When** the audit runs, **Then** a finding `tool.required_missing` names the tool.
4. **Given** the CLI on a product build, **When** the audit finds any problem, **Then** the command exits 5 with error code `studio.toolsafety.audit_failed`, and the error message lists the finding count and the first ten findings (code, tool, role, path).

---

### User Story 4 - Drift fails governance (Priority: P2)

A governance test compares the census produced by the build with the committed golden census. Adding, removing or changing a tool, its schema, its class or a role subset changes the census and fails the test until the golden census is regenerated through its one documented update command and committed.

**Why this priority**: Silent drift of the reachable tool surface is the risk; the golden census makes every change reviewable.

**Independent Test**: Run the governance test; edit one byte of the golden census and see it fail with the first differing line.

**Acceptance Scenarios**:

1. **Given** the committed golden census, **When** `governance.r6_role_subset_census` runs, **Then** it passes.
2. **Given** a golden census that differs from the built census, **When** the test runs, **Then** it fails and prints the first differing line and the update command.

### Edge Cases

- A tool registered only under the merge grant (song.merge, song.promote) is listed with host `midigenesis_ws_mcp` and `grant: merge`; it is reachable only after the person grants it, and the rule that no role may be offered it still applies.
- A role of kind offline has an empty subset; it is listed with size 0 and no finding.
- A role entry naming a tool that exists in neither registry nor the song tools is a finding `role.unknown_tool`.
- Song tools have no MCP capabilities; their permission class is derived from their declared class (read and analyze: read_only; propose: candidate_write).
- Numeric properties without both minimum and maximum are counted in `unbounded_numbers` for information and do not fail the audit (the registry rules require bounds on strings and arrays only).
- `--dry-run` has no effect beyond the envelope flag: the command writes nothing in either case.
- The command needs no song project; `--project` is accepted and ignored for consistency with the studio family.
- Without `--json` the command prints one summary line: tool count (registry and song), role count, finding count and pass or fail.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio family MUST offer `studio toolsafety audit` on both studio hosts (`midigenesis_ws` and `midigenesis_studio_core`), with `--json` giving the `mg.studio.cli/1` envelope; it needs no song project and writes nothing.
- **FR-002**: The census MUST list every tool of the plain MCP registry, every tool of the song-workspace MCP registry including the merge-grant tools, and every core song tool, one row per tool name, sorted by name, with the fields listed in US1 scenario 3.
- **FR-003**: A tool's input schema MUST be checked independently of registration: every object schema (root, nested properties, array items) closed by `additionalProperties: false`; every string with `maxLength` and every array with `maxItems` (MCP registry tools; song tools are bounded by their handlers, see Clarifications); every `required` name present in `properties`. A violation is a finding naming the tool and the JSON path (codes `tool.open_schema`, `tool.unbounded`, `tool.required_missing`).
- **FR-004**: The census MUST list the 20 role profiles in role-table order with kind, workspace-binding and session-binding subset sizes, classes offered, strict count (the larger of the two binding sizes) and tool names; offered tools are counted as strict tools and each binding is limited separately.
- **FR-005**: Every role entry MUST resolve to a known tool (`role.unknown_tool`), be of class read, analyze or propose (`role.class`), declare neither `project.mutate` nor `export.render` and not be a project-mutation or export tool (`role.mutating`), each role MUST have at most 20 strict tools in each binding (`role.too_many_strict`), and each entry's offered strict projection MUST pass the existing role-tool validation (provider strict-schema subset, no identity, path, session or project field; `role.contract`); each finding names the role and the tool.
- **FR-006**: The census MUST be deterministic: no times, paths, build ids or host names; the same build gives the same bytes.
- **FR-007**: The audit MUST accept injected inputs in tests (extra tool rows, a replacement role table) so the failure paths are exercised without changing the product tables; the product command always audits the shipped tables.
- **FR-008**: A failing product audit MUST exit 5 (`studio.toolsafety.audit_failed`) with the finding count and the first ten findings (code, tool, role, path) in the error message; a passing one exits 0 with `pass` true and zero findings.
- **FR-009**: The golden census MUST be committed in the repository and compared byte for byte by `governance.r6_role_subset_census`; it is regenerated only by one documented update command; a mismatch prints the first differing line and that command.
- **FR-010**: The audit MUST stay offline and inside the process: no provider, network, file write or process launch; it reads only the compiled-in tables.

### Key Entities

- **Tool row**: one reachable tool (name, source, hosts, grant, class, capabilities, mutating, closed, bounded, required_ok, unbounded_numbers, strict, roles, schema_sha256, description_sha256).
- **Role row**: one role profile (role, kind, workspace and session subset sizes, classes, strict_count, tools).
- **Finding**: code, tool, role (may be empty), path (may be empty), message.
- **Census**: format `mg.toolsafety.census`, version 1, counts, tool rows, role rows, findings, pass.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The census lists 100% of the tools of both MCP registries and of the song tools, and all 20 roles.
- **SC-002**: 0 findings on the shipped tables; every role subset has at most 20 strict tools, all of class read, analyze or propose.
- **SC-003**: Each of the planted defects (open nested object, unbounded string, missing required property, role offered a mutating tool, role offered 21 tools, unknown tool) produces exactly the documented finding naming the tool and, where applicable, the role.
- **SC-004**: The built census equals the committed golden census byte for byte.
- **SC-005**: The three named tests pass: core.r6_tool_contract_audit, cli.r6_toolsafety_audit, governance.r6_role_subset_census.

## Assumptions

- "Strict" means offered to a model as a strict client tool; every role-offered tool is strict, so a role's strict count equals its offered-tool count in the binding with the most tools (Clarifications Q1).
- The MG-196 permission class is the side-effect class the registry records (read_only, candidate_write, project_mutation, export); "mutating" means project_mutation.
- The golden census lives beside its tests; its update command is the test runner's `--write` mode, as for the command catalog page.
- Exit 5 is the studio table's validation-failed code (kExitValidation, MG-662).
- Dependencies: MG-644, MG-662, MG-651, MG-652 (all pass).
- Evidence: `.autonomy/evidence/MG-692/` keeps the log of the three named tests, the full Release ctest log, the census produced by the build and their sha256 with the tested revision.
