# Contract: backlog.r8_109 tests (mg_studio_tests test_composer_session_ext <slot>)

| CTest | slot | passes when |
|---|---|---|
| backlog.r8_109.ac01 | toolArmsCompared | both arms through the tool-calling mock; tools on: tools offered and a tool called, tools off: none; first staged change approved; report has range, counts, identical yes + verdict; a planted one-note edit gives identical no with the event listed |
| backlog.r8_109.ac01_planted | toolArmsComparedPlanted | MG-221's report (tool calls and log only) fails the verdict oracle; two offline arms (no provider, so no tools) fail the tool-use oracle |
| backlog.r8_109.ac02 | stagedPlanContracts | six contracts hold together after the plan session |
| backlog.r8_109.ac02_planted | stagedPlanContractsPlanted | each contract planted wrong is named by the check |
| backlog.r8_109.ac03 | pendingAfterCancel | after cancel: statuses kept, document unchanged, no new role in the log; a staged change can be approved (1 undo step); also a cancel while roles are still to run (the critic's request held): later roles never run, nothing sent after it, nothing applied, no claim of staged changes (staging happens only at review) |
| backlog.r8_109.ac03_planted | pendingAfterCancelPlanted | a cancel that rejects staged changes fails the pending oracle |
