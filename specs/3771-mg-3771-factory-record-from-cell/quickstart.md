# Quickstart: Factory record from-cell (MG-3771)

1. Build `midigenesis` (agent-ninja-release, target midigenesis) and `mg_core_tests`.
2. Run the planted-folder test: `ctest --preset agent-ninja-release -R "cli\.factory_from_cell"`.
   It plants a run folder with a built-in sheet's re-assembled request, a replied attempt whose reply is the funk-002
   dev chart, run-id.json and a build block, then checks from-cell → record check → post → deliver (AC-1), the
   refusals (AC-2), the event times (AC-3) and an older folder's marked fallbacks (AC-4).
3. Runner fields: `ctest --preset agent-ninja-release -R "factory_run"` checks run-id.json, run_id and the build block
   with and without a gate ref.
4. On a real F200 folder (read-only check first): `midigenesis factory record from-cell --run RUN --cell 7 --song
   RUN/songs/007 --gate-ref "gate MG-3768 run 20261220T035231Z"`, then `factory post`, `state`, `deliver` and
   `notes write` as in the reference script.
