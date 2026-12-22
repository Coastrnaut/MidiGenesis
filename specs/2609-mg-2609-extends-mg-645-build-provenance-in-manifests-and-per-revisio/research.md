# Research

## R1 Where the build of a version is kept
- Decision: an optional object `build` in the version's `revision.committed` record; for the first version, in `workspace.created`.
- Rationale: written in the same transaction; no layout change (another branch may add one); precedent `plan_origin` (MG-1236).
- Alternatives: new columns (a migration that could collide); one record per build change (wrong after an older program wrote in between).

## R2 Where the build of an audit row is kept
- Decision: one event `provider.audit.build` with the row number, in the append transaction.
- Rationale: the hash chain covers a fixed text (MG-1718); a new field there would break the old values.
- Alternative: derive it from the linked version. Rejected: refused exchanges have no version.
- Limit: the event is not covered by the chain. The contract says so.

## R3 Exact versions
- Qt: `Qt6_VERSION`; `not_used` when built without Qt. Python: the version printed by the interpreter that the
  experiment scripts use. CMake: `CMAKE_VERSION`. Platform kit: the Windows or macOS SDK
  version; `not_used` on Linux.
- Text that is not of the form of a version becomes `unknown`, so no path can get in.

## R4 What is compared
- Decision: SMF export version 3 of the stored music against the replay, as in `studio reproduce` (MG-670). The first
  differing event comes from the parsed tracks.
- A version whose plan is attached but that was saved without a new compile (a rename, for example) is still replayed.

## R5 How a song was made
- Decision: read the `mgl.*` entries that the compiler stores in the song. The served model is not in the song; the
  caller gives it (`BundleOptions::servedModel`), taken from the version that first held the plan.
- The studio window gives none; the field is then null.
