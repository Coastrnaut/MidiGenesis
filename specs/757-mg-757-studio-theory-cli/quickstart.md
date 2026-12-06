# Quickstart: MG-757

```text
midigenesis mgl compile tests/fixtures/r6/main/songs/main-03.mgl --out s.mid --project s.mgproj --seed 1
midigenesis_ws studio theory check --input s.mgproj --rules all --json          # exit 0, outcome findings|refused|classified|clean|not_applicable
midigenesis_ws studio theory key --input s.mgproj --mode notes_only --profile kk --json   # exit 0
midigenesis_ws studio theory key --input s.mgproj --profile as --json           # exit 2, key.unknown_option
midigenesis_ws studio theory export-notes --input <fixture>.mid --passage-id <id> --json
midigenesis_ws studio theory check --notes tests/fixtures/r6/theory/dev/<list>.notes.json --rules vl.range --json
midigenesis_ws studio theory check --input s.mid --humanize off --json        # exit 7, studio.theory.realisation_unknown
ctest --preset agent-ninja-release -R "^(cli\.r6_theory_check|cli\.r6_theory_key|cli\.r6_theory_export_notes)$"
```
