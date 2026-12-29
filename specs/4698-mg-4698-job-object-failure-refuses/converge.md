# Converge: MG-4698 part 1 (T017)

Judged from the code and the test text at 158376e8a8. **No build or test has run yet**: the lead has not named a slot, so
every row below is "written", not "shown". The evidence column becomes a log only after T009, T011, T013 and T015.

| Requirement | Code | Test assertion (tests/cli/factory/test_factory_job_object.cpp) |
|---|---|---|
| FR-001 end before the request; look without waiting; 5 s | src/qt/claude_cli.cpp:266-283 (`joined`, `p.state()`/`waitForFinished(0)`, `kill`, `waitForFinished(5000)`, return before the write at :296) | refused: 2 `request` lines for 3 songs (:136) |
| FR-002 `cli.job_object`, "nothing was sent", not started | claude_cli.cpp:278-283 (`r.started = false`, `refused(..., Unsupported, "cli.job_object", ...)`) | refused: code and class (:122), reached_model false (:125), "nothing was sent" (:127, :129) |
| FR-003 ended by itself keeps its result | claude_cli.cpp:275 (no refusal when NotRunning) | ended_itself: never cli.job_object (:162), exit_code 7 (:165) |
| FR-004 refused / job_object / pause, rerun named, others not tried | src/ai/factory/factory_run.cpp:322-323 (mapping), :1793-1795 (halt factory.job_object) | refused: next step names `factory rerun --cell 3` (:127), paused (:130), songs 4-10 without attempt (:133) |
| FR-005 never sent again by itself; only rerun | existing MG-4047 rule (a refused cell stays open; `again` text, factory_run.cpp:301) | refused: restart leaves song 3 at attempt 1 (:143); rerun sends it once (:150) |
| FR-006 studio route, joined calls, off Windows unchanged | seam only via `f_.program.fake` (factory_cli_route.cpp:56); the block is inside `#ifdef _WIN32`; studio route never sets endProcessTree | unchanged mode (:182) and the area tests in T013 |
| FR-007 seam and the fake's request record | claude_cli.h testJobFail; factory_cli_route.h/.cpp; factory_host.cpp:76-85; fake_claude_cli.cpp (`FAKE_CLAUDE_REQUESTS`, `exit_now`) | all three modes use them |
| SC-001 | as FR-001/FR-004 | :120-136 |
| SC-002 | as FR-003 | :162-167 |
| SC-003 | as FR-005 | :143, :150 |
| SC-004 | unchanged mode | :182; T013 area run |
| SC-005 five plants | C:/GIT/MidiGenesis-tmp/spec-handover/planted-MG-4698-{go-on-without-job, refused-as-started, refused-after-write, ended-refused, no-pause}.patch | T015 (not run) |

Covered by design, with no test of their own (analysis G1, G2):

- Enter and Esc on a paused run: the existing refused-cell rule of MG-4047 and its tests, which this change leaves alone.
- Two programs at once: each call makes its own unnamed job object (`CreateJobObjectW(nullptr, nullptr)`).
- Kill points: the attempt record is written before the send (MG-4047, MG-4369); this change adds no write.

Open: T009, T011, T013, T015 (slot); T018 (generated lists). `mg_ledger bind` for MG-4698 was not done: the brief says not
to write the ledger.
