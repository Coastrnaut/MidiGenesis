# Research: MG-3800

Sources are the product code at the branch head; nothing external was needed.

## R1 Format version

- Decision: `mg.evidence.egress_capture/2` with four more required fields; `/1` is refused as unusable.
- Rationale: a file of version 1 cannot meet AC-1. No product code writes captures yet, so nobody has to convert files.
- Alternatives: optional names in version 1. Then a capture without names would still be accepted.

## R2 Order of the checks

- Decision: unusable, network use seen, used by another attempt, other names, and then the existing ledger rules (double
  halt, duplicate, order).
- Rationale: the first two exist and keep their codes. "Used" before "other names" is the clarified order.

## R3 The run folder name

- Decision: the last part of the real path of `--run-dir` (links and "." resolved).
- Rationale: the operator may type the folder in several ways. The name on disk is the same for all of them.
- Alternatives: the full path. It would break when a run folder is copied to another place.
