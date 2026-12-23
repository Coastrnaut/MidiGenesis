# Converge: MG-4237

Read on 2026-12-23 at 709e64d638. "core" is tests/orchestration/recheck/key_flip_recheck_check.cpp
(`core.mg4237_key_flip_recheck`), "cli" is tests/orchestration/recheck/key_flip_auto_run.cmake
(`cli.mg4237_key_flip_auto_run`), "window" is the slot `keyFlipIsKeptAsInThisWindow` of tests/gui/test_album_loop_panel.cpp
(`test_album_loop_panel`). All three were run on 2026-12-23: section "Run" below.

| Item | Where it is met | Test (planted fault) |
|---|---|---|
| FR-001 two named rules, old one the default | include/midigenesis/orchestration/key_recheck_rule.h:16-19; defaults critique_iteration.h:59, :178, :181, autonomy_loop.h:249, revision_arms.h:56, autonomous_album.h:77; the window src/gui/album_loop_panel.cpp:112 | core:246-258 [today's rule by name and by default], :384; window |
| FR-002 when the field is kept | src/orchestration/critique_iteration.cpp:98-117 (`keepFlippedKey`), :242-251 | core:120-143, :290-300 |
| FR-003 status and warning | critique_iteration.cpp:249-250 | core:120-143 |
| FR-004 otherwise broken | critique_iteration.cpp:246-251 (status stays `broken`) | core:166-189, :259-289 |
| FR-005 key detail | critique_iteration.cpp:110-117, :208 | core:145-164; cli:75-94 |
| FR-006 the loop's step | src/orchestration/autonomy/autonomy_loop.cpp:373, :875 | cli:240-288 [two planted logs, :107-109] |
| FR-007 the option of the three commands | src/cli/studio/studio_auto.cpp:275-279, :301, :758, :914; src/cli/studio/studio_core.cpp:856; album src/composer/autonomous_album.cpp:464; revise src/orchestration/revision_arms.cpp:262 | cli:356-380 onward (bad value exit 2); core:327-383 |
| FR-008 the critique iteration | critique_iteration.cpp:496 | core:384 checks the default only; a critique round with a flipped key is not tested by itself (gap below) |
| FR-009 byte-identical otherwise | critique_iteration.cpp:208 (written only when set) | core:212-226, :301-326; cli:146-200 |
| FR-010 frozen values | the estimate and the loop's own checks are not touched | core:301-326 |
| FR-011 no declared key | critique_iteration.cpp:98-117 | core:259-289 |
| FR-012 the option is named on standard error only | critique_iteration.cpp:252-256, :262; studio_auto.cpp:269-271, :468, :812, :928; autonomous_album.cpp:476-477 | core:212-231; cli:117-136, :340-342 [hint planted in `warnings`] |
| FR-013 the window's rule | src/gui/album_loop_panel.cpp:112; src/gui/album_loop_panel.h `runOptions()` | window [planted-4237-window-old-rule.patch] |
| US1/AC1, SC-001 | FR-002, FR-003 | core:232-258; cli:240-288; window |
| US1/AC2 | FR-001, FR-012 | core:199-231; cli:289-342 |
| US2/AC1, AC2, SC-002 | FR-004 | core:259-289 |
| US3/AC1, AC2, SC-003 | FR-005 | core:145-164 |
| US4/AC1, AC2, SC-004 | FR-009, FR-011 | core:259-289, :301-326 |
| SC-005 | FR-006, FR-007, FR-012 | cli |
| SC-006 | FR-013 | window |

## Gaps

- FR-008: the critique iteration takes the rule in one line (critique_iteration.cpp:496); no test runs a whole critique round
  whose edit flips the key. The re-check it calls is tested directly.
- By decision (research and lead, 2026-12-22) the three commands still refuse such an edit without the option, so AC-1 of
  the ledger holds in the studio window and with `--key-recheck scale-share-v2` only.
- Known limit of the spec: the loop's selection still compares its own `brief.key` check.

## Run, 2026-12-23

Trial branch trial/reader-fixes-1 at 4b33fa6408 (main 496b67fb6a with this feature, two more reader fixes and
fix/midi-faults-reader), Windows Release. Logs in C:/GIT/MidiGenesis-tmp/trial-reader-fixes-1, patches in
C:/GIT/MidiGenesis-tmp/spec-handover. All 102 tests of the joint regex pass (test3.log), run again after the last planted
fault was taken back. The product guards and the full suite are the gate's.

| Task | Evidence |
|---|---|
| T018 | the 3 tests of quickstart.md, `core.r6_recheck_gate`, `backlog.r8_368.ac01`, `backlog.cap_0550.ac01_...` and the `cli.auto_` tests: passed (15 tests); the E29 trace oracle `core.r7_auto_trace` and `cli.r7_auto_trace`: passed (trace.log) |
| T019 | no rows needed: `governance.test_audit_complete` is not a registered test (census.log: 0 tests) |
| T026 | old4237-compare.log: OK. The old program is the trial built without this feature's changes in src and include (mg4237-src.patch taken out), so nothing but MG-4237 differs. Run, revise and album answer byte for byte the same; the album refuses two repairs of t2 for the key alone |
| T027, T028 | `test_album_loop_panel`: passed |
| T029 | planted-4237-window-old-rule.patch: `test_album_loop_panel` red in `keyFlipIsKeptAsInThisWindow` ("repairs refused only for the flipped key estimate: 2") |

Found by the first run, and fixed in a2f6502f1d:

- FR-012, "once per refused edit": the album printed the same line twice for two refused edits of one track. Each line now
  names pass and iteration (src/composer/autonomous_album.cpp:476-478).
- The CLI test split a hint at its semicolon and counted the halves; its revise case gave a plan that was not main's
  (refused since MG-4158). It now starts from main's own plan with one note put back by hand (key_flip/flip.mgl,
  revise-ops.json; base.mgl is gone).
