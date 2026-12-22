# Data model: MG-2974

| step | verb | exit | required JSON fields |
|---|---|---|---|
| 1 | create DIR --title T --json | 0 | ok, workspace |
| 2 | info DIR --json | 0 | ok, id, title, branches |
| 3 | compose DIR --form ... --seed N --rounds 0 --json | 0 | ok=true, provider_calls=0, main_unchanged=true, proposal.branch, proposal.hash |
| 4 | history DIR --json (and --branch proposal) | 0 | ok, revisions |
| 5 | merge DIR --from P --into main --json | 0 | ok=true, schema mg.ws.merge/1, target.token |
| 6 | merge ... --base TOKEN --apply --json | 0 | ok=true |
| 7 | promote DIR --candidate REV --hash H --into main --json | 0 | ok=true (preview; main unchanged) |
| 8,9 | export DIR --out A.mid / B.mid --format mid --json | 0 | ok, bytes, export_report |
| 10 | validate DIR --json | 0 | ok, problems |
| 11 | command DIR --request FILE (workspace.info) | 0 | a JSON object |
| P1 | create DIR2 --title T --no-such-option | 2 | DIR2 empty |
| P2 | merge ... --base OLD_TOKEN --apply --json | 7 | main head unchanged |
