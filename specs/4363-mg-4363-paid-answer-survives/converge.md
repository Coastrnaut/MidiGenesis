# Outside converge: MG-4363
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged
This replaces the author's earlier converge.md; that one stays in Git history.

Read only, no build or run. Entry point: `midigenesis_ws studio ...` (src/cli_ws/ws_cli.cpp:2752 → studio::run, src/cli/studio/studio_core.cpp:777; the holder
`ArrivedReplies arrived` is declared outside the try at :780-781). Request runner (studio script, album panel, src/gui/album_panel.cpp:220): executeRequest
(studio_core.cpp:1398 holder, :1404-1405, :1460, :1476-1477). Commands: `provider send` (src/cli/studio/studio_provider.cpp:1272 row; dispatchProvider records the
reply :531-547; `--out` check :651-669), `song create` (src/cli/studio/studio_song.cpp:1163 row; kept plan :777-779; rerun rule :567-597).
Tests: core.mg4363.answer_after_exception (mode throw), .answer_after_write_failure (sweep), .answer_after_out_failure (out), .prose_answer_shown (prose),
.answer_stdout_fails (stdout); all tier_gate, all Passed in gate 2 (tests/core/CMakeLists.txt:1689-1700, tests/cli/studio/song/paid_answer_check.cpp). They call
studio::run with the built-in registry (check.cpp:185, :194), the same function the CLI calls, with a mock provider and a test host.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | holder outside the try in run (studio_core.cpp:780) and executeRequest (:1398); reply recorded right after the send (studio_provider.cpp:531, :533 refusedText of a failed call, :547 prose) | yes | answer_after_exception (send, create, executeRequest :360, studio run :369-390), prose (refusedText case) | Passed | - | - | - |
| FR-002 | ArrivedReplies::fill (studio_core.cpp:503-514) `received`/`received_earlier`; blocks() (:517-534); script lines via Executed::received (:1405) | yes | answer_after_exception, answer_after_write_failure (checkUnusable :449-468), prose | Passed | `received` {text, bytes, sha256, stop_reason, turn, usable}; marker lines | throw :326-328, prose :699-720, sweep :455-468 | - |
| FR-003 | blocks() studio_core.cpp:530 | yes | prose, throw (wholeBlock) | Passed | "----- start of the provider's reply: not a JSON object, not usable (stop reason ..., N bytes, SHA-256 H) -----" | prose (:699 exact line), throw (:328) | - |
| FR-004 | records keep stop reason, length, SHA-256 only; no text on stderr | yes | throw (:325, :341 storedNowhere), sweep (:511), prose | Passed | - | - | - |
| FR-005 | catch blocks studio_core.cpp:1386-1391 and :1476-1477 → arrivedNote (:536-544) | yes | answer_after_exception | Passed | "the provider's reply had arrived and is returned with this error; it was booked once and nothing was resent" | throw (:322-324: exit 1, studio.internal, "nothing was resent", never "nothing further was written") | - |
| FR-006 | provider send `--out` checkOutputPlace with probe before reservation (studio_provider.cpp:651-669 → studio_core.cpp:399) | yes | answer_after_out_failure | Passed | "... Nothing was sent" | out (:557, :578) | - |
| FR-007 | failed run-file save after the send → studio.io.output naming the file (studio_provider.cpp, after :669) | yes | answer_after_out_failure (also beside prose, reader AA 7) | Passed | "the run file <path> was not written (...); the reply is shown above and nothing was resent" | out (:605, :639) | - |
| FR-008 | prose kind (studio_provider.cpp:547) → exit 10 studio.provider.malformed_reply | yes | prose_answer_shown | Passed | marker "not a JSON object, not usable" | prose | - |
| FR-009 | song create store failures after arrival show the reply unless kept (studio_song.cpp:777-779) | yes | answer_after_write_failure (sweep-create, -refused, -prose :540-542) | Passed | "... is not stored" | sweep | - |
| FR-010 | rerun rule studio_song.cpp:567-597 (studio.song.uncertain, exit 7) | yes | answer_after_write_failure (rerun after each N :521-530) | Passed | "Add --abandon-uncertain to record it as abandoned and ask again" | sweep (:529 names the option) | - |
| FR-011 | emit checks stdout (studio_core.cpp:761-762, :819-820) + lostNote (:546); SIGPIPE ignored on non-Windows (src/cli_ws/main.cpp:56-58, studio_core_host_main.cpp:64-66) | yes | answer_stdout_fails (Windows gate); cli.mg4363.stdout_closed_pipe is registered only off Windows and is not in this gate | Passed | "error: studio.io.stdout: standard output could not be written; the provider's reply (N bytes, SHA-256 H) could not be shown anywhere ..." | stdout (:853) | - (the closed-pipe part is for Linux/macOS CI) |
| FR-012 | one reserve per send (studio_provider.cpp:505), no error path resends | yes | throw (:329), sweep (dispatched() per N :506), prose | Passed | "booked once" | as FR-005 | - |
| FR-013 | kept draft named: fill() `draft` (studio_core.cpp:514), plain sentence (:721-722) | yes | answer_after_exception (keptDraftCase :408-428) | Passed | "the plan made from the provider's reply is kept in the song on draft branch X; studio song status shows it" | throw keptDraftCase (:423) | - |
| FR-014 | docs/cli/README.md:3683-3695, :5354 | n/a (process: documentation checked by reading) | - | - | as quoted there | none | - |
| SC-001 | as FR-009, FR-007 | yes | answer_after_write_failure (sweep over every store write, valid/refused/prose, send JSON/prose) | Passed | - | - | - |
| SC-002 | as FR-010, FR-012 | yes | sweep, throw | Passed | - | - | - |
| SC-003 | as FR-006 | yes | answer_after_out_failure | Passed | - | - | - |
| SC-004 | as FR-008, FR-004 | yes | prose_answer_shown | Passed | - | - | - |
| SC-005 | as FR-011 | yes | answer_stdout_fails | Passed | - | - | - |

## Gaps
None. Notes: every task box (T001..T031) is still open although the code and the five gate tests exist and passed; the planted-fault patches
(T018, T027, T030) have no recorded run. The stored-but-not-taken-up plan is the separate item MG-4416 named by the spec itself [money], not a gap of this id.
