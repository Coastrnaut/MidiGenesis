# Research: MG-612 Round 5 tooling bootstrap

No external sources are needed (tooling over repository data). Decisions follow the MG-582 precedent (commit
`6c2f2988`, `specs/582-mg-582-round-4-tooling-bootstrap/`) and the MG-611 amendment mechanism.

## R1 One extend implementation for every round
- **Decision**: Turn the MG-582 extend into a per-round configuration (`ROUNDS = {4: ROUND4, 5: ROUND5}`) with the Round 4 call signatures kept as defaults.
- **Rationale**: Round 4 tests and fixtures keep working unchanged; Round 5 gets identical refusals and the same field set; no copy of ~200 lines of safety logic.
- **Alternatives**: a second copy of the extend code (drift between rounds); replacing `--round 4` (breaks the Round 4 history tests the lead asked to keep).

## R2 Baseline that includes the owner amendment
- **Decision**: Round 5 baseline_count is 611 (MG-001..MG-611); declared_total adds amendment records only while `round4` is the newest block; `amend-round4` is refused once `round5` exists.
- **Rationale**: MG-611 is a committed, gated record; after Round 5 starts the Round 4 amendment list must be frozen or the declared scope becomes ambiguous (644 vs 643).
- **Alternatives**: rewriting the round4 block to 581 + 30 (violates "prior data never changes").

## R3 Where Round 4 checks read Round 4 text
- **Decision**: The Round 4 archive when it exists, else `autocreator.md` (older checkouts, synthetic fixtures).
- **Rationale**: Mirrors how MG-582 moved the Round 3 checks; fixtures without the archive keep their meaning.
- **Alternatives**: hard-switching to the archive (breaks synthetic Round 4 fixtures that have no archive).

## R4 Heading separator
- **Decision**: Normalize the owner's hyphen headings to the em dash in the active plan; the owner file stays unchanged; the audit proves equality modulo the separator. Same as MG-582 R3.

## R5 Round 5 real-validation sub-gate
- **Decision**: MG-642 only ("approved real Claude and local Qwen song and album production run within a new owner spend cap").
- **Rationale**: Plan section 1: "Paid real runs need a new owner spend cap; MG-642 stays blocked until the owner sets one". Every other Round 5 acceptance is automatable (mocked providers, fixtures, synthetic ratings labelled as such). Reversible before the extend (manifest and constant change together).

## R6 Report timing
- **Decision**: Owner review title, evidence index rows, release readiness area and handoff bounds switch on the `round5` declaration; the final reconciliation report is regenerated now because its Round 4 plan path changes to the archive.
- **Rationale**: Nothing the agent may not edit changes before the extend; `governance.final_reconcile_check` stays green.
