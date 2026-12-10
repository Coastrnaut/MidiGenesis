# Contract and Safety Requirements Checklist: Recipes interface, validation, CLI and MCP tools

**Purpose**: Requirements-quality review (unit tests for the English of spec, plan and contracts) before tasks/analyze
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the criterion; it says nothing about the
implementation. Depth: standard; audience: reviewer at merge; focus: API/contract completeness, validation and codes,
determinism and byte identity, MCP read-only safety, offline/no-provider.

## Requirement Completeness

- [ ] CHK001 Are all members of a recipe document, with type and allowed values, specified? [Completeness, Spec §FR-002, data-model]
- [ ] CHK002 Is every finding code of FR-006 mapped to the field(s) it can be reported on? [Completeness, Spec §FR-006, data-model]
- [ ] CHK003 Are the contents of the five built-in recipes (roles, strategies, instruments, ranges, tempo, key, form) specified somewhere reviewable, not left to implementation? [Gap, Spec §FR-003]
- [ ] CHK004 Is the compose manifest's member list complete enough to reproduce the run (recipe version, seed, tempo, build)? [Completeness, Spec §FR-010]
- [ ] CHK005 Are the CLI output formats (text and JSON) defined for every subcommand? [Completeness, contracts/recipes-cli.md]
- [ ] CHK006 Are the MCP tools' input bounds (string lengths, role and parameter counts) stated? [Completeness, contracts/recipe-mcp-tools.md]

## Requirement Clarity

- [ ] CHK007 Is "inside the role's arrangement lane" defined (which lane table, and what applies to roles without a lane)? [Clarity, Spec §US2-3]
- [ ] CHK008 Is the field-order rule for findings unambiguous for nested members (params inside a role)? [Clarity, Spec Clarifications, data-model]
- [ ] CHK009 Is it clear which preset settings a recipe inherits (grammar, bars per chord, groove, humanization) and which it overrides? [Clarity, Spec §FR-007, research R1]
- [ ] CHK010 Is the meaning of "short form (about 16-32 bars)" precise enough to test? [Clarity, Spec §FR-003]
- [ ] CHK011 Is "printable" for text members defined (ASCII 0x20..0x7E)? [Clarity, data-model]

## Requirement Consistency

- [ ] CHK012 Do the exit codes in FR-009 agree with the canonical exit-code table (6 = export/generation)? [Consistency, Spec §FR-009, research R6]
- [ ] CHK013 Is the drum/percussion range rule consistent between Edge Cases, FR-006 and the data model? [Consistency]
- [ ] CHK014 Do spec, contract and data model agree on the `min_energy` checks (`recipe.bad_param` vs `recipe.silent_role`)? [Consistency, Spec §FR-006, data-model]
- [ ] CHK015 Is the tempo rule consistent between validation (40..200, min<=default<=max) and compose overrides (inside the recipe range)? [Consistency, Spec §US1-4, §FR-006]

## Acceptance Criteria Quality

- [ ] CHK016 Can SC-001's "independent check" be met without using the product's own MIDI reader, and is its expectation source independent of product output? [Measurability, Spec §SC-001, plan §6]
- [ ] CHK017 Is SC-002's planted set defined as "one per applicable code", with the codes that do not apply to a single document (`recipe.bad_migration`, `recipe.unknown`) excluded explicitly? [Measurability, Spec §SC-002]
- [ ] CHK018 Is SC-005 measurable on a named machine state and recipe? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK019 Are migration resolution scenarios (exact id, migration source, unknown, near miss, bad catalog) all covered? [Coverage, Spec §US3]
- [ ] CHK020 Are failure paths for compose covered: unwritable output, engine fallback, invalid recipe, tempo outside range? [Coverage, Spec Edge Cases, §US1-4]
- [ ] CHK021 Are oversize, non-UTF-8 and duplicate-key documents covered for both CLI and MCP? [Coverage, Spec Edge Cases]

## Non-Functional: Determinism, Safety, Offline

- [ ] CHK022 Is byte identity of every existing compose path without a recipe stated as a requirement with a named proof? [Completeness, Spec §FR-007, §SC-004]
- [ ] CHK023 Are the MCP tools' read-only class, capability, closed schemas and absence of file/shell/network access stated? [Completeness, Spec §FR-011]
- [ ] CHK024 Is the no-provider/no-network/no-key rule stated for validation, composition and the MCP tools? [Completeness, Spec §FR-012]
- [ ] CHK025 Is it stated that existing MCP tools, schemas and tool_version values stay unchanged and that tool-count goldens change only by the three new tools? [Consistency, Spec §FR-011, plan §5]
- [ ] CHK026 Is the absence of any quality or listening claim for the built-in recipes stated? [Assumption, Spec Assumptions]

## Dependencies and Assumptions

- [ ] CHK027 Are the predecessor merges (MG-1010, 1018, 1023, 1030, 1032) and the successor dependents (MG-1069 and later) recorded? [Dependency, Spec Input]
- [ ] CHK028 Is the reliance on the existing presets' strategies serving their roles stated as a validated assumption (validation proves pairing), not assumed? [Assumption, research R4]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
