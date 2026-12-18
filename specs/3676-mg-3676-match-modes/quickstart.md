# Quickstart: MG-3676

1. Build Release through the build token; run `ctest -R "^(analysis\.match_.*|cli\.events|cli\.chart_edit_trace|cli\.chart_accept|cli\.chart_score_batch)$"`.
2. Chord: `midigenesis events pair parent.mid child.mid --match identity --json` on a C-E-G -> D-F-A chord at one onset:
   one group, `ambiguous: true`, 3 ids each side, no pairs at that onset. Same with `--match edit-2tick`.
3. Hook (local, private): for each of the 8 steps, `midigenesis events hook final.mid --map maps/<id>.json --o-sha256
   <O MIDI sha>`; print surv8's tab rows; compare byte for byte with hookmaps/surv8.txt (97 occurrences, 0 surviving).
4. Comparison (local, private): write a steps TSV from ledger/steps.tsv; `midigenesis events compare steps.tsv --json`;
   record compared/changed/failed and the changed step ids in local-runs.md (counts and hashes only).
