# MG-576 evidence notes

- Red phase: `red-phase.log` was recorded after the guide text was drafted but before the checker knew the
  `privacy-security` guide (exit 2, unknown guide). The first real checker run then failed with 3 findings (a symbol
  cited in the wrong file and two unattributed blanket phrases, "nothing is stored" and "never stored"); the guide was
  corrected and the rerun passed (`green-checker.log`).
- Threat register: T26..T32 added; every cited test resolves through `scripts/threat_check.py`, whose test discovery now
  also reads `tests/*.cmake`, `mg_add_qtest(<name>` registrations and `tests/workspace_qt` stems. The generated
  `docs/security/threat-model.md` was regenerated with `--write`; T01..T25 are unchanged (T01 and T20 stay open with
  their MG-150 planned mitigations).
- Converge: no gaps beyond the pending CTest run and commit (tasks T015, T016).
- No provider requests, no downloads, no external sources (S960..S969 unused).
