# Contract: phrase authors (MG-1628)

- `studio song lineage --track T --bars A-B` result (and song.phrase_lineage.json in exports) gains
  `"authors": {"roles": ["melody", "arranger"], "person": true, "import": false, "system": false}`.
- Record check: `lineage.roles` when `authors` does not match the listed steps.
- Every other field is unchanged.
