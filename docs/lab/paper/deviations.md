# Deviations and pre-run checks (append-only)

1. **2026-12-03, pre-run interface check (not a result).** The `generate --key NOTE:scale` spelling was checked on
   preset `house` (not a paper brief) for F#, Eb, Bb, C# and Ab. All were accepted and stored the right tonic, so the
   structured arm cannot fail on note spelling. Nothing was tuned.
2. **2026-12-03, X3 parameter set.** The catalog of the pinned build lists 6 strategies with a parameter named
   `density`, 6 with `energy` and none named `velocity`.
   - The preregistered "velocity/dynamics parameter where exposed" is therefore not available under that name.
   - `energy` is run as an **exploratory** secondary on both notes per bar and mean velocity, labelled exploratory.
   - Parameter levels map L in {0.2, 0.4, 0.6, 0.8} onto each parameter's own [min, max] range.
3. **2026-12-03, X4 deferred.** The workspace CLI (`midigenesis_ws`) was not part of the first clean build (target
   `midigenesis` only). X4 runs after a second build of that target from the same pinned source, or is reported as
   not run.
4. **2026-12-03, pinning.** The worktree HEAD carries paper-doc commits on top of 6e97dd06.
   `git diff 6e97dd06 HEAD -- src include CMakeLists.txt CMakePresets.json cmake tests` is empty, so the built source
   equals the pin.
5. **2026-12-03, X6 gap fill (found after the run, not tuned).** The CLI `analyze` of the pinned build reports 39 of
   the 110 registered metrics. `interval.gap_fill` is not among them, so all 120 of its X6 values are missing.
   - This is recorded as "not measurable through the CLI": neither a pass nor a metric failure.
   - The other 7 X6 metrics are reported as run.
   - Measuring the remaining registry metrics would need the in-process registry (a product-side harness), which this
     paper does not add.
6. **2026-12-03, X2 ceiling (found after the run).** Both arms satisfied every scored constraint on all 24 briefs, so
   the paired test has no non-zero differences.
   - The template prose is regular enough for the offline parser, so X2 cannot discriminate.
   - It is reported as a ceiling or null result, with the template named as the limitation.
   - Any paraphrase follow-up is exploratory and is labelled so.
5. **2026-12-03, X4 run (`exp/x4_run.py`, binary `build/windows-msvc/Release/midigenesis_ws.exe`).**
   - Edits go through `change.commit`, which takes a whole replacement score. There is no operation that names a
     track or note by reference, so "a reference to a nonexistent track or note id" cannot be expressed as written.
     The id faults were run as an unallocated note id (at or above `nextId`), a duplicate note id and a duplicate
     track id. The 10 invalid types were fixed from the score reader and envelope validator before the run.
   - 56 of 80 invalid edits were refused with exit 4 (`ws.command.param`, score reader), not 5 or 7. They count as
     refused under the brief's rule ("or an explicit refusal in the response", `ok: false`). The exit-5/7-only rate is
     reported beside the primary rate (24/80).
   - The X4 log keeps the `common.run` record format but stores the full stdout of each `command` request, because a
     400-character tail can cut off the refusal code.
   - A harness smoke test ran once on B09 (not in the X4 set) into a scratch folder before the recorded run. No case
     was changed after it.
   - Stale-base edits are built on the older revision's exported score and sent with that revision's token. Each
     locked-track case locks the drawn track first with `lock_change` if it is not already locked (41 recorded
     setup commits, all accepted).
