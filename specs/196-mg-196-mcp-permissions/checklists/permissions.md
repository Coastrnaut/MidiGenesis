# Permissions Requirements Checklist: MG-196 MCP permissions

**Purpose**: Reviewer-owned requirements-quality review of capability classes, grants, denial, audit and forbidden tools
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Is every capability of the closed set assigned a default (granted or not) and a grant path (launch, embedding API, never)? [Completeness, Spec §Clarifications, data-model.md]
- [ ] CHK002 - Is the class of every built-in tool derivable from its declared capabilities without exceptions? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the denial response shape and its content (missing capabilities, how to grant) specified? [Completeness, contracts/permissions.md]
- [ ] CHK004 - Are the audit fields, capacity and exclusions (arguments, results, session ids) specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "unauthorized mutation" defined for each write class (candidate write, project mutation, export)? [Clarity, Spec §US1]
- [ ] CHK006 - Is the order of checks (unknown tool, permission, argument validation, handler) unambiguous? [Clarity, contracts rule 1-4]
- [ ] CHK007 - Is the effective-grant rule for restricted sessions stated precisely (intersection, workspace.session kept)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is the MG-195 export confirmation consistent with the export.render grant (one mechanism)? [Consistency, Spec §Assumptions]
- [ ] CHK009 - Are listing rules (all tools listed regardless of grants) consistent with the protocol's stable-list requirement? [Consistency, research.md R3]
- [ ] CHK010 - Is the behaviour change for candidate writing (now needs a grant) reflected in user documentation requirements? [Consistency, plan Migration]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are unknown tools, repeated grants, narrowing that would widen, and closed sessions covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Are invalid command-line grants (unknown, forbidden, project.mutate) covered with an exit behaviour? [Coverage, contracts Command line]

## Security and Non-Functional

- [ ] CHK013 - Is the forbidden-word list explicit and checked against existing names to avoid false refusals? [Security, research.md R5]
- [ ] CHK014 - Is the requirement that no grant can name a shell, network, file or credential capability stated and measurable? [Measurability, Spec §SC-002]
- [ ] CHK015 - Is the offline default preserved (no requirement adds a connection or listener)? [Security, Constitution II/III]
- [ ] CHK016 - Is it stated that logs and audit never contain secrets or user data? [Security, Constitution VII]

## Dependencies, Evidence and Regression

- [ ] CHK017 - Are reliance on host-side approval prompts and its limits documented? [Assumption, Spec §Assumptions]
- [ ] CHK018 - Are gate tests and evidence files named? [Traceability, plan Gate]
- [ ] CHK019 - Is byte-identical listing of existing tools required? [Regression, Spec §SC-004]
