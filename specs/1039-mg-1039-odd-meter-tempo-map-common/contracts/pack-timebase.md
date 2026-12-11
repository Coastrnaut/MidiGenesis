# Contract: MG-1039
- `mg_oracle_smf --bars FILE.mid`: one line per bar start `bar N tick T us U` (U = microseconds from tick 0 rounded
  to nearest, from the file's own tempo and meter events in track 0); refusal as `--check`.
- `smf_contract_tool pack <case> DIR`: writes the production folder for the case into DIR; exit 0 or 1 with the error.
- stems.json meter entry gains `"bar"` (1-based). Checklist meter line: `- [ ] Time signature N/D at tick T (bar B)`.
  Host note line text: Clarifications answer 4.
