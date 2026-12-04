# Build Requirements Quality Checklist: Studio CLI core (MG-662, R6-061)

**Purpose**: Unit tests for the requirements of the studio command family (merge-gate depth)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)
**Audience**: autonomous feature agent and the lead at merge. Out of scope per preamble P2.

Ownership note: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Does every behaviour in the spec (envelope, exit table, dry run, determinism, Qt-free host, version output, PATH start, link allowlists) have at least one Given/When/Then scenario? [Completeness, Spec §User Scenarios]
- [ ] CHK002 Are negative scenarios specified for unknown commands, malformed requests, stale base revisions, existing outputs and persistent-store requests to the Qt-free host? [Completeness, Spec §Edge Cases]
- [ ] CHK003 Are the request and response envelope fields, including nullability of `revision` and `content_hash`, fully defined? [Completeness, Spec §FR-002, data-model.md]
- [ ] CHK004 Is the content of each of the three first commands (`info`, `snapshot`, `do`) defined, including the realise output formats? [Completeness, Spec §FR-009, contracts/studio-cli.md]
- [ ] CHK005 Is the behaviour defined when no Qt deployment tool is available in the build? [Completeness, Spec §US4 scenario 2]

## Requirement Clarity

- [ ] CHK006 Are success criteria measurable (counts, bytes, exit codes) rather than adjectives? [Clarity, Spec §SC-001..SC-007]
- [ ] CHK007 Is "in-memory copy" for dry runs defined for both the in-memory and the persistent project mode? [Clarity, Spec §FR-007, Plan §Assumptions]
- [ ] CHK008 Is the accepted `--clock` and `--seed` syntax stated, with the error for an invalid value? [Clarity, Spec §US2 scenario 4, Plan §Assumptions]
- [ ] CHK009 Is "realise command" defined as a concrete command line? [Clarity, Spec §US3 scenario 1]
- [ ] CHK010 Is "the same meaning" for exit codes across binaries defined by a comparable key? [Clarity, Spec §US1 scenario 5, data-model.md]

## Requirement Consistency

- [ ] CHK011 Do the functional requirements agree with all five Clarifications (location, dry run, no `midigenesis` extension, new codes, offline)? [Consistency, Spec §Clarifications]
- [ ] CHK012 Do the plan Assumptions (verdicts exit 0, actor is the person, core-only host) agree with the spec requirements? [Consistency, Plan §Assumptions, Spec §FR-006]
- [ ] CHK013 Are the link allowlist requirements identical in spec FR-012 and the plan build section? [Consistency]

## Error and Exit-Code Semantics

- [ ] CHK014 Is the one exit-code table (0-10) stated with each code's meaning, and do 0 and 2-7 keep the workspace meanings? [Spec §FR-004]
- [ ] CHK015 Is it required that every error code maps to exactly one documented exit code, and that a registration outside the table fails a named test? [Spec §FR-005]
- [ ] CHK016 Is it explicit that verdicts go in `result.outcome` with exit 0 and that no new numeric code is introduced without amending the table? [Spec §FR-006]
- [ ] CHK017 Is the exit code of a dry run required to equal the real run's code? [Spec §FR-007]

## Traceability

- [ ] CHK018 Does every acceptance scenario map to one of the nine named tests? [Traceability, Plan §Tests]
- [ ] CHK019 Are the evidence files named (deterministic transcript, link-check file)? [Traceability, Plan §Assumptions]

## Constraints

- [ ] CHK020 Is the Qt-free core and Qt-free studio library constraint stated with a configure-time check? [Constraint, Spec §FR-012]
- [ ] CHK021 Is offline operation (zero outbound connections, no provider contact, 0 USD) stated? [Constraint, Spec §FR-014]
- [ ] CHK022 Are privacy rules stated: no credentials in output or evidence, output paths not echoed, caller fixed as the person? [Constraint, Spec §Edge Cases, Plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
