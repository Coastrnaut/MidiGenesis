# rr-s22 missing and partly-done ideas

## Musician-facing product gaps
- R-IDEA-32207 (partly done): a part written against a harmony that later changes still commits; no warning that it is now out of date with the chords.
- R-IDEA-32254 (partly done): melody and transition engines only partly respect section boundaries (closing tones, longer final notes, fills); not the default everywhere.
- R-IDEA-32267 (partly done): MIDI import is strict; a slightly malformed file from another tool is refused instead of recovered with a warning.
- R-IDEA-32302 (partly done): compiled lab songs are kept by the Python keep_songs helper; the C++ keep-songs command (backlog R8-50) is not built.

## Run safety and evidence checks
- R-IDEA-32258 (partly done): per-run call-provenance check (every call names the frozen build) exists only in parts.
- R-IDEA-32265 (partly done): no automatic audit that committed tests never print or assert an outcome before release.
- R-IDEA-32283 (partly done): quiet windows for timing-sensitive entries are a rule, not an enforced machine lock.
- R-IDEA-32270 (partly done): open Track C equivalence limits (manual full-D E04 run, E15 stack depth) remain.

## Python to C++ move and oracles
- R-IDEA-32278 (partly done): large shared experiment Python modules not yet moved to C++.
- R-IDEA-32297 (partly done): research Python deleted only after a C++ rerun; reruns not all done.
- R-IDEA-32295, R-IDEA-32296, R-IDEA-32298 (partly done): independent C++ oracles, bootstrap recomputation checks and cross-machine rounding rules are specified but not complete.
- R-IDEA-32263 (missing): MG-965 needs a wording note correcting its claim that studio.py stays byte-unchanged (no note found in the ledger).

## Future studies (no ledger entry found)
- R-IDEA-32285 (missing): study S2, roles versus a single agent at matched budget.
- R-IDEA-32287 (missing): study S4, how much of the variation comes from the plan versus the seed.
- R-IDEA-32290 (missing): studies S7 section-aware planning, S8 album bible, S10 edit safety.
- R-IDEA-32291 (partly done): common rules for new studies are drafted but not adopted for every study.
