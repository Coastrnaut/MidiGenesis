# Merge of main into the MG-337..MG-341 branch: evidence

Main had moved on by 55 commits (workspace bridges MG-327..331, provider persistence MG-485/490..493 with migrations
0002-0004, playback, accessibility and piano-roll features). The branch merged main so the lead receives a branch that
already builds and tests against it.

Conflict resolution (by the author of MG-337..MG-341):

- Migrations: list ordered 0001, 0002, 0003, 0004, 0005; `kSchemaVersion = 5`; pinned hashes kept for all five; the
  adapter verifies recorded migrations by version. Schema check, Python schema oracle and SQLite oracle extended to the
  five migrations; the MG-340 upgrade test now starts from a schema-4 file.
- Storage port: MG-338..MG-340 orchestration records and MG-485/490/491 provider records both kept. The memory store's
  task-attempt map was renamed `taskAttempts` (the provider ledger keeps `attempts`). The memory store's
  `candidateExists` (MG-490) now answers from the MG-338 candidate records instead of always `false`.
- SQLite adapter: one `optInt`/`optIntOf` helper pair; `readAttempt` overloads for task attempts and provider attempts.
- Research register, sources.json and the research-review inventory: main's versions taken, then S550..S557 re-added
  with the same helper (one section "Round 3 durability and crash recovery sources (MG-337..MG-341)").

Design overlap for the lead to reconcile later (not changed here): MG-485 added a provider-side attempt ledger
(`provider_attempts`, states reserved/dispatched/completed/failed_unsent/failed_sent/uncertain/cancelled, keyed by a
session label and budget) while MG-339..MG-341 use the 0001 `attempts` table plus the 0005 `request_journal` (keyed by
task, with intent/dispatch marks, retry links and person resolutions). Both are durable and both refuse silent resends;
a future orchestration feature should link a task attempt to its provider attempt (or retire one of them) so budgets
are not counted twice.

Results on the merged tree:

| Log | What |
|---|---|
| configure.log, build-release.log | Full Release build after the merge (/W4 /WX clean) |
| ctest-release-full.log | Full Release ctest before the merge commit existed: 558/560; the 2 failures (governance.round2_audit, governance.round3_migration) reported ledger source revisions "not an ancestor of HEAD" because main's gate commits were not yet ancestors of the uncommitted merge |
| ctest-governance-after-merge-commit.log | The same governance tests after committing the merge: 3/3 passed |
| core-configure.log, core-build.log, core-ctest.log | Qt-free core-only build and the full core ctest: 264/264 passed |

Coming collision flagged by the lead: MG-359 (session service) will add `sessions`, `session`, `tasks`,
`taskDependencies`, `eventsFor` and five transaction methods to the same ports. This branch already adds
`session(const SessionId&)` returning `WorkspaceSessionRecord`, `task(const TaskId&)`, `insertSession` and
`insertTask` for the same schema tables; when MG-359 lands, one set should be kept (same rows, same tables) rather than
two overloads.
