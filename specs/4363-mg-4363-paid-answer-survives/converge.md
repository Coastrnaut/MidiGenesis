# Converge: MG-4363

Read at abe6cfcfd7 (feat/mg-4363-paid-answer-survives); nothing compiled or run yet. Line numbers are of that tip.
Planted patches: C:/GIT/MidiGenesis-tmp/agent-alias-scratch/planted-4363-<name>.patch.

| Item | Where it is met | Test (planted patch) |
|---|---|---|
| FR-001 holder outside the try, both runners | src/cli/studio/studio_core.cpp:757, :1317 (run); :1352, :1413 (executeRequest); record studio_provider.cpp:496-497 | core.mg4363.answer_after_exception (throw-no-holder, dispatch-no-record) |
| FR-002 `received` / `received_earlier` / blocks | studio_core.cpp:482-512 (`fill`, `blocks`), :682-688 (`withArrived`), emit :690-742 | throw, sweep, out, prose modes; `received_earlier`: repair-cut mode (no-received-earlier); a replaced turn 0 is not shown: repair-served (replaced-turn0-shown); a refused reply is never usable: repair-unsent and sweep-create-refused (refused-marked-late, refused-stays-whole) |
| FR-003 marker lines | studio_core.cpp:496-512 | throw (whole), out (whole), prose (prose-dropped); cut: core.mg4205.cut_reply |
| FR-004 never stored, never on standard error | the text stays in ArrivedReplies only; run file unchanged (studio_provider.cpp:keepReceived) | every mode: storedNowhere, the run file, `err` without marker (reply-in-run-file: the run file holds the text) |
| FR-005 exception message | studio_core.cpp:1339-1346, :1428-1431; `arrivedNote` :514-522 | throw (message checks) |
| FR-006 `--out` place before the send, probe | studio_core.cpp:387-414 (`checkOutputPlace`); studio_provider.cpp:627-633 | out (out-checked-after-send, no-probe) |
| FR-007 failed write after the send | studio_provider.cpp:661-667 | out (out-write-drops-reply) |
| FR-008 prose shown | studio_provider.cpp:553-556, :654-656; studio_song.cpp:582; MG-4205 amendments/001.md; song_flow_check.cpp cut-plain-prose | prose (prose-dropped) |
| FR-009 store failures in song create | via the holder (song.cpp:592, :638 return as before; emit shows) | sweep (dispatch-no-record) |
| FR-010 rerun refused | studio_song.cpp:531-545; a refused plan whose refusal was not recorded: the branch after it | sweep, create reruns (rerun-asks-again); sweep-create-refused (refusal-asked-again) |
| FR-011 standard output checked | studio_core.cpp:735-740; `lostNote` :524-531 | stdout (stdout-unchecked) |
| FR-012 booked once | dispatch unchanged (one reserve, one settle); no path re-sends | every mode: `attempts(...)` count (second-send: the dispatch sends twice and books twice) |
| FR-013 kept draft named | studio_core.cpp:493 (`draft` in fill), :698-699 (plain sentence); studio_song.cpp:693-694 (`keep`) | throw (create); sweep shownOrKept; plain sentence alone untested (T020) |
| FR-014 the page | docs/cli/README.md, `song create` and `provider send` | read by hand; no test reads the sentences |
| SC-001 | sweep prints writes swept and runs after the send | sweep |
| SC-002 | | sweep, throw, out, prose, stdout |
| SC-003 | | out |
| SC-004 | | prose |
| SC-005 | | stdout (provider send, consent show) |
| US1/AC1-3, US2/AC1-2, US3/AC1, US4/AC1-2 | as the FRs above | as above |

Other checks:
- T016 by reading. tools/evidence/entries/e14.cpp reads the run manifest, the error code and the exit code of a
  provider command. All three are unchanged: the run file is content-free, exit 10, `studio.provider.malformed_reply`.
  The new `received`, the appended message note and the probe file are not read. e15 and e42 read success output of
  song create with valid mock plans, which is unchanged. The scripts were not run.
- Records to regenerate (lead): the CLI reference and the command catalog (song create's output schema gains
  `received_earlier`, and `received` is reworded).
- Gaps: nothing is compiled or run (T002, T017, T018). T020 and T021 are open.
