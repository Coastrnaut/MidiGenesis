# Quickstart: MG-757

```text
midigenesis mgl compile tests/fixtures/r6/main/songs/main-03.mgl --out s.mid --project s.mgproj --seed 1
midigenesis_ws studio theory check --input s.mgproj --rules all --json          # exit 0, outcome findings|clean
midigenesis_ws studio theory key --input s.mgproj --mode notes_only --profile kk --json   # exit 0
midigenesis_ws studio theory key --input s.mgproj --profile as --json           # exit 2, key.unknown_option
midigenesis_ws studio theory export-notes --input <fixture>.mid --passage-id <id> --json
ctest --preset agent-ninja-release -R "^(cli\.r6_theory_check|cli\.r6_theory_key|cli\.r6_theory_export_notes)$"
```
