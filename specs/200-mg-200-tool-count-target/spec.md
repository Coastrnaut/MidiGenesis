# Feature Specification: MG-200 Tool count target

**Feature Branch**: `worktree-agent-aaa4b5b3f3248b5cd` (spec directory `200-mg-200-tool-count-target`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-200 Tool count target: Deliver at least 100 meaningful callable operations or independently
parameterized registered strategies with discoverability. Acceptance: Count distinct tool contracts separately from strategy count;
no aliases or schema inflation."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: Which number does the round-2 target of 100 apply to? → A: To the union named by the scope ("callable operations or
  independently parameterized registered strategies"); it is met by a single counted kind, the registered generator strategies
  (292 at the time of writing), while tool contracts (70) and distinct operations are reported separately and never summed into
  the target.
- Q: What exactly is an alias and what is a variant? → A: Alias: two tools with equal input schema, output schema, capabilities
  and side-effect class (gate: zero). Variant: tool B whose output schema, capabilities and class equal tool A's and whose input
  property names are a strict subset of A's (role-scoped conveniences such as generator.melody over generator.run); reported,
  excluded from distinct operations, never counted toward the target.
- Q: How is the catalog document kept honest? → A: Generated deterministically from the built-in registry and the discovery tools'
  outputs; CTest `mcp.tool_catalog_current` runs `midigenesis_mcp --print-catalog` and compares with `docs/mcp/tool-catalog.md`.
- Q: Are metrics counted? → A: No; the 110 metrics are reported (MG-275 has its own target) but are measurements, not operations.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An honest count of what a client can do (Priority: P1)

A reviewer or client wants to know how many distinct things the MCP server offers. The count separates typed tool contracts from
the registered strategies those tools can run, never counts the same operation twice under another name, and shows that at least
100 meaningful operations or strategies are reachable and discoverable.

**Why this priority**: The round-2 target (100) is the feature's acceptance.

**Independent Test**: Compute the catalog: number of tool contracts, tools that are role-scoped variants of another tool, alias pairs
(must be 0), and strategy counts per kind, each obtained from the discovery tool a client would use; compare with the registry and
with hand-checked expectations; the target passes only on a counted kind that is both discoverable and callable.

**Acceptance Scenarios**:

1. **Given** the built-in registry, **When** the catalog is computed, **Then** tool contracts equal the registry size and alias pairs
   are zero.
2. **Given** the generator strategies listed by the discovery tool, **When** counted, **Then** every id is distinct and the count is
   at least 100, and each strategy is runnable through the generic run tool.
3. **Given** a hypothetical alias (a second tool with the same input contract, output contract and capabilities), **When** the
   catalog is computed, **Then** it is reported as an alias and the gate fails.

### User Story 2 - A generated tool catalog (Priority: P1)

A developer or host user reads one document listing every tool with its class, capabilities, inputs and purpose, plus the counts;
the document is generated from the registry and a test fails when it is stale.

**Independent Test**: Regenerate the catalog text and compare it with the committed document; any registry change without a
document refresh fails the test.

### Edge Cases

- Tools sharing an input contract but producing different outputs (e.g. several tools taking only a session and project) are not
  aliases.
- Role-scoped convenience tools (same output contract and capabilities, input properties a subset of a generic tool's) are reported
  as variants and excluded from the distinct-operation count; they are still counted as tool contracts.
- Template aliases (alternate names of arrangement templates) are not counted as strategies.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalog MUST report tool contracts (registry size), distinct operations (contracts minus variants), variants
  (with the tool they vary), alias pairs, and strategy counts per kind (generator strategies, mutation operators, crossover kinds,
  arrangement templates) and metrics (reported, not counted toward the target).
- **FR-002**: Every strategy count MUST be obtained from a discovery tool's own output (as a client sees it), with distinct ids.
- **FR-003**: The target check MUST require at least 100 for a kind that is discoverable and callable with independent parameters
  (generator strategies via `engines.search`/`generator.describe` and `generator.run`) and MUST fail on any alias pair.
- **FR-004**: A generated document `docs/mcp/tool-catalog.md` MUST list every tool and the counts; a test MUST fail when it differs
  from the generated text. `midigenesis_mcp --print-catalog` prints it.
- **FR-005**: No tool is added unless the target requires it (no padding).

### Key Entities

- **ToolCatalog**: counts, tool rows (name, title, class, capabilities, required and optional inputs, variant_of), alias pairs,
  strategy counts, target result.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Alias pairs = 0; tool contracts = registry size; variants listed by name.
- **SC-002**: Generator strategies discoverable and callable >= 100, all distinct.
- **SC-003**: The committed catalog document equals the generated one (byte-equal after line-ending normalization).

## Assumptions

- "Meaningful callable operation" = a tool contract that is not an alias or variant; "independently parameterized registered
  strategy" = a registered generator strategy with its own id, version, parameters and ranges, listed by `engines.search` and run
  by `generator.run` (proven per strategy by `test_mcp_generators::everyStrategyReachable`).
- No new tool is needed if the strategy count meets the target; tool contracts are reported, not padded.
