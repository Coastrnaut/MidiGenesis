# Docs Checklist: Studio CLI guide and experiment cookbook (MG-738)

**Purpose**: Requirements-quality review of the guide, the cookbook and their checks (research-only domain set)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all guide topics (overview, opening a song, envelope, exit codes, determinism flags, provider and consent rules, script mode) named as requirements? [Completeness, Spec §FR-001]
- [x] CHK002 Is "documented in the guide" defined precisely enough to be checked (one index row per studio command, both directions)? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK003 Are all six experiment families named, with the commands each recipe uses? [Completeness, Spec §FR-004, Clarifications]
- [x] CHK004 Is the recipe line format (command, expected exit, placeholders) specified so a reader and the test read the same thing? [Clarity, Clarifications, Plan §Design 3]
- [x] CHK005 Is it specified how recipes that need revision ids (not known in advance) are written? [Gap, Research]

## Requirement Clarity

- [x] CHK006 Are the locations of the guide and the cookbook stated, with the deviation from the R6 proposal recorded as a reversible decision? [Clarity, Clarifications, Research]
- [x] CHK007 Is "the exit-code table matches the catalog" defined (which table, which rows, both directions)? [Clarity, Spec §FR-003, Plan §Design 2]
- [x] CHK008 Is "transcript is checked" defined (what each transcript line holds, what makes a line pass)? [Clarity, Spec §FR-005, Key Entities]

## Requirement Consistency

- [x] CHK009 Are the test names consistent across spec, plan, contract and quickstart (governance.r6_cli_docs, docs.r6_cli_cookbook_runs)? [Consistency, Spec §SC-005]
- [x] CHK010 Is the checker language consistent with the constitution and the owner's C++-tooling rule, with the R6 proposal's Python checker recorded as overridden? [Consistency, Research]

## Acceptance Criteria Quality

- [x] CHK011 Are success criteria measurable (counts and percentages for commands, codes, families, lines)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK012 Is the evidence log named with its location? [Completeness, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK013 Are failure scenarios defined (undocumented command, unknown command in a recipe, wrong exit code, missing family)? [Coverage, Spec §US1-3, §US2-2, §FR-003]
- [x] CHK014 Is the behaviour without the studio command line program (Qt-free core build) specified? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is it specified that recipes write only inside the test's work folder? [Edge Case, Spec §Edge Cases]

## Non-Functional (offline, providers, cost)

- [x] CHK016 Are offline, zero outbound connections and 0 USD stated as requirements with a check (provider values limited to mock and replay)? [Non-Functional, Spec §FR-006, Contract]
- [x] CHK017 Is the real-provider variant described as optional, needing consent and budget, never run and out of pass? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK018 Is "no product behaviour change" stated? [Completeness, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK019 Are the dependencies on the command catalog (MG-684) and the parity map (MG-732) stated? [Dependency, Spec §Assumptions]
- [x] CHK020 Are the fixtures the recipes rely on named (R6 test songs, provider mock scripts)? [Dependency, Plan §Design 3]

## Notes

- Review each item against spec.md, plan.md, research.md and contracts/docs-check.md; fix the documents for any item not met.
