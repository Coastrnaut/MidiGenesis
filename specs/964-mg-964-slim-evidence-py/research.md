# Research: MG-964

## R1 Forwarding without --json
- Decision: call mg_evidence without `--json`; MG-950's contract makes the bare document evidence.py's bytes.
- Rationale: byte identity with no parsing in the wrapper; condition 10 has nothing to class on this side.
- Alternatives: parse the envelope and print `result` (rejected: a second formatter).

## R2 cli-reference
- Decision: removed; exits 2 naming the catalog page target; the two governance.r6_cli_reference_* tests keep their
  names and check the generator's output.
- Rationale: MG-916 already makes the generator write cli.md byte-identical.

## R3 Oracle tests
- Decision: tests/evidence/registry/oracle.py loads evidence.py from the `mg_evidence equiv export --old-rev` copy.
- Rationale: the oracle stays independent of the new code (T1) and the comparison keeps its subject.

## R4 Missing counterparts
- Decision: a verb whose mg_evidence form is absent at implement keeps its Python as a named exemption.
- Rationale: the owner rule (remove only after proven equivalence).

## R5 Inputs
- Decision: dev dry runs, planted bundles, a planted release folder, a planted manuscript fragment and a synthetic
  registry, all committed under tests/r6/evidence_slim/planted with no holdout path text.
