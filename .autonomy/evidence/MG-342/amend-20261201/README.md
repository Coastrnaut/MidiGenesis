# MG-342 amendment 2026-12-01: separate undo steps inside the autosave pause

Owner decision 2026-12-01: "Separate undo steps": every person edit is its own undo step, even inside the autosave
pause; durable saves still batch. Recorded in docs/round3/migration.md and the amendment section of
specs/342-mg-342-manual-edit-autosave/contracts/autosave.md (spec.md and plan.md text kept as recorded).

Base: main 2495b4c2 (worktree branch). Host: owner's Windows 11 development machine, MSVC + Qt 6.11.1. Agent light-check
policy: Release build plus Qt-free core Release build; Debug not built; no timing benchmarks; GUI tests offscreen.

| Log | What |
|---|---|
| red-phase-core-build.log | Tests first: `workspace_autosave_core_check` does not compile against the unchanged code (no `pendingSteps()`, no `FlushResult::commits`) |
| red-phase-build.log, red-phase.log | Release build of the changed GUI tests (exit 0) and their ctest run: 2/2 failed |
| red-phase-test_studio_autosave.txt | QTest log: the burst is 1 version instead of 5; with the 500 ms pause one undo after compose + edit reverts the compose too |
| red-phase-test_shell_parity.txt | QTest log: with the pause-0 workaround removed, undo of the edit leaves 0 notes (the compose was reverted with it) |
| configure.log, core-configure.log | Release and core-only configure |
| core-build.log, build-release.log | Core-only Release and full Release builds after the change (exit 0) |
| core-ctest.log | `ctest --preset windows-msvc-core-release`: 394/394 passed |
| ctest-release.log | Targeted Release ctest (`document|autosave|workspace|shell|undo|studio|recovery|^(governance|docs|ux)\.`): 185/186 passed; the one failure is `ux.inventory_drift` for actions of the MG-387..391 merge (history search, promote candidate, storage cleanup) that this base predates; main fixed it in e3bdc90f; this change adds no UI |

What the tests show: with the default 500 ms pause, a compose and an edit 100 ms later are stored after the pause as two
versions in one write transaction (counted with a store wrapper in the core check and with COMMIT statements on the
document's own SQLite connection in the studio test: 1 for the batch, 1 for the undo); one undo reverts exactly the
edit, a second the compose, redo brings the compose back; after reopening, the history lists the edit right after the
compose with the exact contents, and undo/redo continue from the stored stacks. Ten edits 100 ms apart become ten
versions in order (labels newest first "nudge 9".."nudge 0", consecutive sequences) with one store attempt and one
write transaction. A step equal to its predecessor stores no version; a refused step refuses the whole batch (nothing
stored, as one stored copy was before); a storage failure keeps every step pending in order and the retry stores them
separately. test_shell_parity passes without its pause-0 workaround. User-profile paths in logs are replaced by
%USERPROFILE%.

## After merging main (MG-547..551, asynchronous store on the workspace writer thread)

`merge-main/`: the branch merged with main (no reset). `AsyncStoreJob` now carries the ordered `std::vector<GestureStep>`
(`steps`), `storeEdit()` stores them on the writer thread through `DocumentBridge::editSequence` (one version per step,
one transaction) and returns `StoredEdit::commits`; `finishAsync()` adopts the head as before; a writer storage failure
puts the in-flight steps back before newer pending ones. The UI thread still never stores when the pause is above 0.
The core check gained a writer-path case (compose + edit 100 ms later -> one job with two steps, two versions, one
counted write transaction, one undo reverts exactly the edit; storage failure keeps both steps in order).

| Log | What |
|---|---|
| merge-main/core-build.log, merge-main/build-release.log | Core-only Release and Release builds after the merge (exit 0) |
| merge-main/core-ctest.log | `ctest --preset windows-msvc-core-release`: 417/417 passed |
| merge-main/ctest-release.log | Targeted Release ctest (`document|autosave|workspace|shell|undo|studio|recovery|async|interaction_latency|startup|open_progress|^(governance|docs|ux)\.`): 198/198 passed, including test_studio_autosave, test_shell_parity, test_async_jobs, test_open_progress, studio.startup, perf.interaction_latency_smoke and perf.startup_resume_smoke (smoke passes only; no timing benchmark run) |
