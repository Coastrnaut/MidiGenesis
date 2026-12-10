# Data model: MG-1082

## Census row (tests/governance/r8/python_census.tsv)
Tab-separated, `#` comments, header `path	class	successor	reason`.
- path: repository-relative posix path of one tracked `.py`/`.pyw` file (unique).
- class: `native` | `exception` | `pending` | `historical`.
- successor: native -> `<command> / <parity test>`; exception -> approval id from the fixed set
  (`speckit`, `daw-host`, `stats-oracle`, `theory-reference`, `citations`); pending -> `MG-NNNN`; historical -> `-` or a
  reference.
- reason: non-empty text.
Validation: FR-004 defects unknown, stale, unclassified, pending-without-successor, unapproved-exception, empty reason,
duplicate path.

## Reconciliation row (tests/governance/r8/mg965_reconciliation.tsv)
`task	file	tasks_state	actual	bytes	sha256	consumers	decision	successor`
- task: T007, T008, T009, T013, T018 (all five required).
- file: one path or `-` (T013 has no file of its own; T018 names two files separated by `;`).
- actual: `present` or `removed`; bytes and sha256 (LF-normalised) of each present file, `;`-joined in file order.
- consumers: `;`-joined sorted consumer paths (R2) of the module(s), excluding the file itself.
- decision: amendment reference; successor: MG id(s).
Validation: recomputed actual/bytes/sha256/consumers equal the row (defect `reconciliation-drift <task>`), all five
tasks present.

## Retention cross-check
Each non-comment row of thin_wrappers_retained.txt with an empty region and a `[census: <class> <successor>]` tag:
the census rows of its path (or glob) must all have that class and successor (defect `retained-but-not-pending` or
`retention-mismatch`); a whole-file residual without the tag is a defect `retention-untagged`.
