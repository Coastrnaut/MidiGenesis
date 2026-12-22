# Quickstart: MG-3450

Build (slot, through the token): `--target mg_core_tests mg_studio_tests`.

- `ctest --preset agent-ninja-release -R "^(core\.brief_personal|test_brief_personal_gui|test_proof_e_gui)$"`
- Expect `brief_personal_check: OK` (planted fixtures flagged by kind, clean fixtures 0 findings, Keep byte-identical,
  Sanitise spans only, refusal with zero transport calls, planted check-removed case caught) and the GUI test passing
  for Keep, Sanitise, Edit and Cancel.
- Existing `test_proof_e_gui` stays green (clean sentences: no question, unchanged rows).
