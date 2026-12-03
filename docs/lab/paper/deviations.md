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
