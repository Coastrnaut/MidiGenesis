# Data model: MG-3720

- **Member** (members.tsv row): set A|B, id, path, sha256, source, dialect (may be empty in set B), genre.
- **Row dialect**: member dialect, else `set_b_dialect` (set B only).
- **run.json** (`mg.fidelity.run.v1`): adds `set_b_dialect` (string or null) and `stage_timeout_s` (integer).
- **rows.tsv**: unchanged columns; new examples `STAGE:timeout` (c02) and `input_sha_mismatch` (c01).
- **members.json**: read for `members_sha256`; members.tsv beside it must hash to it.
