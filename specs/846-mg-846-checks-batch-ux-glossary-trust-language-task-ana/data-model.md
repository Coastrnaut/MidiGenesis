# Data model: MG-846

- Parity record (`tests/repo_check/parity/r6-270.json`): `{batch, mg, note, checks: [{check, tests[], replaces[],
  cases: [{case, old: {exit, defects, defects_digest}, new: {...}}]}]}` (MG-836 schema read by batch-parity).
  Validation: every registered test of this batch appears once; each case old == new; replaced files absent; a
  `current-tree` case exists for each check that replaces files.
- Planted case: (name, mutation of one input file, expected exit, expected needle).
