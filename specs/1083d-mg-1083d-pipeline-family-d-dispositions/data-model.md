# Data Model: MG-1083d

- Census row (python_census.tsv): `path<TAB>pending<TAB>MG-1085<TAB>reason` for
  tests/r6/pipeline/orchestrator/fixtures/analyses/{_common,e81,e82,e83,e84,e85,e86,e87}.py; the planted.py row removed.
- Family D map row (family_d.tsv): the 9 rows above (8 fixtures + planted.py) removed. Invariant: family D equals the
  census rows `pending MG-1083` (checked by python-census, defect kinds map-unknown/map-stale).
- Slice row (family_d_slices.tsv): MG-1083d row removed; a `#` completion comment added. Invariant: no slice-unused.
- Reconciliation (mg965_reconciliation.tsv): consumers column equals the tree value (defect reconciliation-drift).
- Caller proof (evidence/caller-proof.txt): `path:line<TAB>kind` per hit; kinds comment, data-row, allowance,
  historical, import, command. Expected: import 0, command 0.
