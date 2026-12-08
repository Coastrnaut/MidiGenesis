# Post-experiments sweep (queued 2026-12-08)

Owner 2026-12-08 (engineering session): "queue it up for after the runs" / "after the experiments". Nothing here
starts before the paid experiment window closes (Sat Dec 12 23:59 EST) and the runs of record are recorded. No
preparation branches before then; the build-input merge ban of the evidence window (owner steering 2026-12-06) holds.
Items get MG ids when the sweep starts, are grouped about 5 per slot agent with the full Spec Kit workflow, and land
through one batch gate.

## Build and test items

| # | Item | Source | Done when |
|---|---|---|---|
| 1 | `real_validation fullsong` honours `--dry-run yes` (today it ignores the flag and sends real requests) | X38 accidental partial MG-375 run, deviations.md item 25 | a dry run sends nothing and prints a worst-case preflight like bench and production; a test proves zero transport attempts |
| 2 | research.r7_runner_slim flake | gate GD (passed only on the rerun) | isolation, RUN_SERIAL or timeout fix; out of the known-flaky list |
| 3 | `mg_oracle_*` targets get the shared warning flags (`mg_add_oracle_target` never calls `mg_apply_flags`) | C4505 chore hand-back | oracle targets build clean with /W4 /w14505 /w15245 and GCC/Clang -Wall |
| 4 | MG-962 open items D16 and D18 | MG-962 merge 548367eec | both closed or given a reasoned disposition |
| 5 | research.r6_pin_manifest runtime on 3-core macOS runners (600 s timeout hit) | macos-ci 48132869664 | only if the freeze fix round did not already settle it |
| 10 | linux-ci information-only "runner vs pin set" record step (as macos-ci has), so a new ubuntu-latest glibc shows up before tests fail | Linux-failures hand-back 2026-12-08 (glibc-2.43 set) | linux-ci prints the runner glibc and whether a matching pin set exists, without failing |

## Spec-first items (rulings needed before implement)

| # | Item | Needs |
|---|---|---|
| 6 | MG-965 follow-up: T007-T009 and T013 and T018 (remove freeze.py, validity.py, run_experiment.py, studio.py residuals) | amendments 001-003; T009 not applicable before MG-769 (owner option A, amendment 002), T018 narrowing of the studio.py and run_experiment.py residuals (amendment 003) |
| 7 | MG-642 album-bible (AB) stage output limit 4096 is too small for the current model (X38 regen: response.truncated, stop_reason max_tokens, AB held) | research and owner ruling: it changes the stage table of a recorded experiment |
| 8 | MG-896 | the run results |
| 9 | Round 8, all remaining Python to C++ (about 45-55 features) | design after the runs of record; research's oracle-independence note |
| 11 | macOS branch retirement (owner-confirmed 2026-12-08 ~18:00 EST, "confirmed", relayed by the PM; the plan only, not the deletion): the Mac session (6ad5f17e6, 2026-12-08 17:19) says platform/macos-arm64 is never merged into main (its history holds the old C55 merge cc1501292 with the licence texts the owner's term scan forbids; about 300 commits already cherry-picked). After the runs: the Mac confirms nothing unpicked is left; the lead takes docs/lab/macos.md as a docs-only commit; a new branch is cut from main (suggested platform/macos-arm64-r8) with a macos-ci on.push.branches edit for the lead to pick; deleting the old branch needs the owner's confirmation | runs only after the runs of record; platform/macos-arm64 is never merged; deleting the old remote branch needs a separate owner confirmation at that time; until then cherry-picks only |
