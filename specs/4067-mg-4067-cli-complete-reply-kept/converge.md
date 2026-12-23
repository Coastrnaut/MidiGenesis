# Converge: MG-4067 (speckit-converge, 2026-12-22, after batch P's targeted run on d6683734a2; P's gate fb5dd0b012 still running)

Outcome: converged; tasks.md unchanged (no Convergence phase). Checked 6 FR, 4 SC, 4 acceptance scenarios (US1 AC1,
US2 AC1-2, US3 AC1), 4 edge cases, the plan's touch-points and constitution I-VII. Judged by reading the code at
fb5dd0b012; no script. Evidence: the lead's report of batch P's targeted run and plants on d6683734a2 (P's gate on fb5dd0b012 has no result yet) (backlog.mg4067.ac01_complete_reply_kept,
ac02_cancel_keeps_unused and ac03_cut_off_saves_stream pass; the 4067 plant is caught). Tests are slots of
tests/qt/test_claude_cli_mg4067_reply_kept.cpp, using the fake stand-in program only.

| Item | Met by (code / test) | Evidence | Gap |
|------|----------------------|----------|-----|
| FR-001 | src/qt/claude_cli_provider.cpp:35-43 `keptReplyKind` (a closing success result: `sawResult && response.ok`, ended at the idle or wall limit), :97-104 (`reply_kept` in the cell record), :107-108 (the stream's response returned); src/qt/cli_studio_route.cpp:96 (`reply_kept` copied into the call record) | `completeReplyKept`: ok, the fixture text, `run_end` idle_timeout, `reply_kept` complete_after_end, reply file holds the text | none |
| FR-002 | claude_cli_provider.cpp:40, :109-110 (the cancel failure kept, the text as `lastKeptReply`); cli_studio_route.cpp:99-102 (written to `replies/call-N.txt`) | `cancelKeepsUnused`: not ok, `run_end` cancelled, `reply_kept` unused_after_cancel, reply file holds the text | none |
| FR-003 | claude_cli_provider.cpp:38 (no complete result: no kind), :109-111 (the run's failure) | `cutOffSavesStream`: `cli.idle_timeout`; plain cancel without `reply_kept` | none |
| FR-004 | claude_cli_provider.cpp:95 (`lastRawStream` only for a started run); cli_studio_route.cpp:103-109 (`replies/call-N.stream.jsonl`, `stream_path` relative), :591 and include/midigenesis/qt/cli_studio_route.h:173 (`<projectDir>/provider/claude-cli`); src/workspace/archive.cpp:397-412 adds only the backup database, manifest, assets and renders, so the provider folder is not in the portable archive | `cutOffSavesStream`: the stream file equals the fixture's lines and `stream_path` is named; `completeReplyKept`: no stream file for a usable reply | none |
| FR-005 | one `send` per call; no retry in the provider or the route | `programStarts() == 1` in all three slots and the plain cancel | none |
| FR-006 | the test drives `CliStudioRoute` (the studio's Claude Code route) with the fake program and its fixtures | the 4067 plant (the empty failure as before) fails ac01 | none |
| SC-001 | as FR-001 | `completeReplyKept` | none |
| SC-002 | as FR-002 | `cancelKeepsUnused` | none |
| SC-003 | as FR-004 | `cutOffSavesStream` | none |
| SC-004 | as FR-005 | `programStarts() == 1` | none |
| US1 AC1, US2 AC1-2, US3 AC1 | as FR-001..004 | the three slots (US2 AC2: the truncated stream with Cancel stays a plain cancel, no reply file) | none |
| Edge: a run that ended by itself | `keptReplyKind` returns "" when the run has no failure (:38) | by reading; the existing `^test_claude_cli` tests pass in P's targeted run | none |
| Edge: a complete reply the stream marks as an error | `response.ok` is false for an error result, so no kind (:38) and the failure stays | by reading (no 4067 fixture hangs after an error result) | none |
| Edge: a run that never started | `lastRawStream` is "" (:95) and no file is written (cli_studio_route.cpp:103) | by reading | none |
| Constitution II (no automatic resend, local data) | one start per send; files only in the song's local provider folder | as FR-004, FR-005 | none |

Round 2 evidence (2026-12-23, slot 7): the planted faults again, one plant build of 2026-12-23 in slot 7 (patch C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-all.patch; results and logs in C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-run/plants.txt and plants-<switch>.log; the sources were restored and `git grep MG_PLANT_ -- src include` finds nothing): MG_PLANT_MG4067 (the empty failure as before) fails ac01_complete_reply_kept and ac01_complete_reply_kept_at_wall_limit; MG_PLANT_MG4067_WALL fails ac02_cancel_keeps_unused and ac01_complete_reply_kept_at_wall_limit. Outcome unchanged: converged.
