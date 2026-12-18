# Quickstart: MG-3704 (operator run, outside the build and tests)

Prerequisites: MG-3703 merged; a Release build copied out of the slot (never run binaries from a gate worktree or a
live slot build); the dataset in `C:/GIT/MidiGenesis-tmp/lakh`. Work folder `W=C:/GIT/MidiGenesis-tmp/lakh-run`. Nothing
under W is committed.

1. Tests (synthetic only): `ctest -R "^evidence\.lakh_"` — all pass.
2. Select: `mg_evidence lakh-select --root C:/GIT/MidiGenesis-tmp/lakh --out-dir $W/select`
   Expect `steps.msd_mismatch.removed` = 895 and `one_per_track` kept = 18,110 (research-lakh.md section 8); report any
   difference with both numbers.
3. Determinism (SC-003): `studio metrics batch --list $W/select/sample1000.tsv --all --lead-lane-from $W/select/sample1000_lead_map.tsv --out $W/s1.tsv --jobs 1`, then
   the same with `--jobs 4` to `$W/s4.tsv`; the two sha256 values are equal. Run lakh-select twice into two folders; the
   four files are byte-identical.
4. Stage 1 (gating): `studio metrics batch --list $W/select/corpus.tsv --all --lead-lane-from $W/select/lead_map.tsv --out $W/stage1.tsv --jobs 4`. Hand stage 1
   to MG-3705 as soon as it is written.
5. Stage 2 (background): `studio metrics batch --list $W/select/rest.tsv --all --out $W/stage2.tsv --jobs 4`.
6. Summary: `mg_evidence lakh-summary --selection $W/select/selection.json --table $W/stage1.tsv [--rest-table
   $W/stage2.tsv] --out $W/summary.json`.
7. Evidence: copy summary.json to `specs/3704-mg-3704-lakh-metric-scoring/evidence/summary.json`, write
   `evidence/run.md` with the input sha256 values, both sample sha256 values, the commit, the counts and the
   attribution (S1261 Lakh, CC-BY 4.0; S1262 MSD; S1263 tagtraum, research-only; S1264 Last.fm, licence unverified).
   Check no 32-hex md5 other than the listed sha256 values and no `TR...` id appears in the committed files.
