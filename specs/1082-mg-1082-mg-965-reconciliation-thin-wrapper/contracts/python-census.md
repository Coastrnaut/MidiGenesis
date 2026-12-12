# Contract: mg_repo_check python-census

```
mg_repo_check python-census [--root DIR] [--files FILE] [--census FILE] [--reconciliation FILE] [--retained FILE] [--self-test]
```

Defaults: tests/governance/r8/python_census.tsv, tests/governance/r8/mg965_reconciliation.tsv,
tests/governance/r7/thin_wrappers_retained.txt under the root.

Output: `DEFECT <kind> <path or task>: <detail>` lines (kinds: unknown, stale, unclassified, pending-without-successor,
unapproved-exception, empty-reason, duplicate, reconciliation-drift, reconciliation-missing, retained-but-not-pending,
retention-mismatch, retention-untagged), then `CLASS <class> <n>` lines, then
`python census: OK (<t> files: <n> native, <e> exception, <p> pending, <h> historical)` exit 0, or
`python census: FAIL (<d> defects)` exit 1; exit 2 when an input cannot be read.
Self-test: `python-census self-test: OK (<n> cases)`.
Read-only, offline, no process start.
