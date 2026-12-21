# Data model: MG-3832

Nothing here is stored in a song or project. All entries are values of one report.

**TraceStep**: track, section (empty for a patch), bar (first note, from 1), origin (`engine:<id>`, `theme:<name>`, `patch`, `base_lock`, or as the source map names it), operation, notes (count, > 0), statements (theme cells: statement, bar, operation, notes), fallback (requested, used, code), repairs (list of reasons). Order: source map order. The sum of `notes` equals the notes of the song.

**ReplaySettings**: seed, engine mode, engine family, follow chords, drum feel, song theme, pad and bass guard. One value is used for every compile of a report.

**SeedDistribution**: plan hash, seeds (1..N, N from 1 to 64, default 8), distinct_results, notes_min, notes_max, per track: name, distinct_results; failed (seeds that did not compile).

**BuildDifference**: value, recorded, this_build. The values are the compiler, the /fp mode, the build type and the engine version, and `voicing` when the recording was made before VOICING was heard although the version text of both builds is equal (MG-1518).

**PlanComparison**: label `hosted variability`, state (measured, not_measured), held equal, varies, plans (source, plan hash, compiles, result hash or reason), distinct_plans, distinct_results.

**Lineage**: state (verified, changed, unknown), chain {versions, complete, problem}, archive {state: not_checked, verified, changed; versions; added_since}, differences (version, value, archived, now; the first 20, with the total), builds (distinct builds of the versions from the replayed one to the first, with their count).

State rules: lineage is `changed` when the chain has a problem or the archive state is `changed`; `unknown` without a song; else `verified`. Replay validity follows FR-002.
