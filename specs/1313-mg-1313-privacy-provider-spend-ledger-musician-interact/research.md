# Research

- **R1 Where the setting gets lost.** `MainWindow` reads all stored settings, but keeps only roles with an AI and tools off (`mainwindow.cpp:595-606`). Nothing else of them reaches the run.
- **R2 When is a role's AI the connection of the run?** When kind, address and model are the same. The Session tab knows all three (`grantProvider`); "Compose with AI steps" hands over a finished provider with the model
  "unreported" (`composer_session.cpp:465-470`), so its `Connection` must carry them too. If one of them is unknown, the role counts as set to another AI: offline and named.
- **R3 Refused: use the role's own AI.** That would send to a second AI in one run and needs a second consent; a run has one connection.
- **R4 Refused: treat roles without a record as offline.** Every song without Role settings would lose its AI roles.
- **R5 Second reviews.** `remainder()` in `coordinator.cpp` already passes on what is left of calls and tokens, so the role's limits hold there if `contextFor` sets them.
- **R6 A second fact.** The offline question: with all chosen roles offline there is no request, so no consent question is asked. This is decided before `grantProvider`.
- **R7 The ledger's test name.** The row asks for a test "backlog.cap_0027.ac01..."; the test is orchestration.role_run_limits. The lead can note it; one name is enough.
