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
4. Stage 1 (gating): `studio metrics batch --list $W/select/corpus.tsv --all --lead-lane-from $W/select/lead_map.tsv --out $W/stage1.tsv --jobs 8`. Hand stage 1
   to MG-3705 as soon as it is written.
5. Stage 2: not run (research-lakh.md section 21, owner decision 248). rest.tsv is counted in selection.json, never scored.
6. Summary: `mg_evidence lakh-summary --selection $W/select/selection.json --table $W/stage1.tsv [--rest-table
   $W/stage2.tsv] --out $W/summary.json`.
7. Evidence: copy summary.json to `specs/3704-mg-3704-lakh-metric-scoring/evidence/summary.json`, write
   `evidence/run.md` with the input sha256 values, both sample sha256 values, the commit, the counts and the
   attribution (S1261 Lakh, CC-BY 4.0; S1262 MSD; S1263 tagtraum, research-only; S1264 Last.fm, licence unverified).
   Check no 32-hex md5 other than the listed sha256 values and no `TR...` id appears in the committed files.

## Measured (2026-12-18, evidence/run.md)
- Step 2 gave one_per_track kept 18,110 (equal to research). The MSD-mismatch step removed 2,276 files; research's 895
  counts tracks, not files. After the validity checks, 13,733 files are in stage 1.
- Step 3: the two sample tables are equal (277abd78…2755), and the two lakh-select runs are byte-identical.
- Step 4: 13,733 rows, 0 failed, table 19bbb1a3…c2bd, scorer 1aa31dbb…2b40, 41.3 min at `--jobs 8`.
- Step 6 wrote evidence/summary.json (ec969f15…87c5).
- `mg_evidence lakh-lead-map --list L --out MAP` writes the same `#N` lead map for any batch list (FR-019). The GigaMIDI
  early scoring uses it.
