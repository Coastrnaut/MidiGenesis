# Quickstart: Append-only attempt ledger per stage (MG-2092)

Prerequisite: a Release build of `mg_evidence`.

1. `ctest --preset agent-ninja-release -R "^backlog[.]cap_0488[.]ac01_append_attempt_attempt_ledger$|^evidence[.]cli_backend[.]switch$"`;
   expected: both pass.
2. By hand in a scratch folder: `mg_evidence attempt-ledger append --run-dir D --stage s1 --cell c1 --attempt 1 --status
   spend_refusal --backend api`, then `lane-switch announce ... --run-dir D`, then `attempt-ledger list --run-dir D`:
   two events, the first byte-identical to the line written first ([contracts/cli.md](contracts/cli.md)).
