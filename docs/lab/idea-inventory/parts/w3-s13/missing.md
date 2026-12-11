# w3 slice 13: missing and partly done ideas

Pin f91f77541. Grouped by the workflow each idea affects.

## generate

- R-IDEA-11309 (missing, tooling): pre-seal feasibility compile of each base plan at check seed 0, returning only codes. Why: briefs that cannot meet scope or lock counts are found before sealing, not after a paid run.
- R-IDEA-11320 (missing, feature): adherence checks every tempo and metre change, not only the first. Why: adherence_instrument.cpp:351-352 reads only the first tempo and metre, so later changes are never judged.

## edit

- R-IDEA-11312 (missing, research): decide whether native scoped regeneration reads requested checks (program, register, density, key, bars) as parameters. Why: if it does, those checks pass by construction and say nothing about the edit.
- R-IDEA-11323 (missing, test): fuzz song.propose_change on the in-app provider path as well as MCP. Why: the in-app route a model uses for edits is not covered by the tool-input fuzz.

## hear

- R-IDEA-11321 (partly done, feature): report half, imperfect and authentic cadence counts beside the seam cadence rate. Why: the subtype is computed, but the rate counts any section ending on V as a cadence.

## export

- R-IDEA-11308 (partly done, test): exported MIDI keeps each MGL track name as the track-name event and every engine note inside its track's REGISTER. Why: the track-name event is written (smf.cpp:165) but no test pins the name match and the register bound together.

## recover

- R-IDEA-11318 (missing, test): the clean-tree check also refuses ignored data under .autonomy/evidence or any corpus-loader path. Why: runner_checks.h:42 checks only scripts and tests/fixtures.
- R-IDEA-11319 (missing, feature): each corpus source gets its own content hash, name, date and provider. Why: corpus_sources.json has no sha256 entries, so regenerated recordings can be read under an old name and date.
- R-IDEA-11324 (missing, tooling): a registered run can start from the freeze commit itself. Why: the record lives only in a later commit, so runs needed a second worktree and a junction.
- R-IDEA-11325 (partly done, tooling): operator wrappers take each entry's outcome from summary.json or a non-zero exit. Why: exit 7 exists, but refused runs were first logged as rc 0.

## other: experiment statistics

- R-IDEA-11316 (partly done, research): anchor each stats-oracle method group to a published worked value. Why: only the ICC group has a published anchor; the others rest on hand goldens.
- R-IDEA-11317 (partly done, feature): the product exports its bootstrap resample indices in one agreed format. Why: without them the oracle cannot recompute percentile, cluster and BCa bounds on the product's own draws.

## other: study brief audit

- R-IDEA-11313 (partly done, research): calibrate the melody-overlap lines on pilot briefs and a held-out split before the rules freeze. Why: the lines are set, but no fixed calibration ladder has been run.

## other: reading research claims

- R-IDEA-11301 (partly done, documentation): tag every manuscript paragraph with one evidence label and its allowed verbs. Why: the label table exists, but not every paragraph carries a label.
