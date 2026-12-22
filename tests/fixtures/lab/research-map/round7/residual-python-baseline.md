# Residual-Python baseline for the 41 in-process entry tests (research lead, 2026-12-07)

Owner decision (relayed by the PM, 2026-12-07): "Convert all 41, scheduled last". Conditions 6.4 (1)-(3) of `docs/lab/paper/v2/equivalence-checklist.md` are binding. Under (3), any assertion that rests on a module attribute override or an internal function call of `analysis.py` stays in a small residual Python file per entry.

This file lists, per entry test on main (caac7aaba), every site that sets an `analysis.py` module attribute or calls one of its functions other than `analyze`. Pattern: `mod.<name> = ...` or `mod.<name>(`. It is the baseline research checks slot-8's residual list against: each site below must be either in the residual Python file, or shown in the assertion map to be unneeded for any assertion (for example a setup default the fake-studio fixture now supplies). A site that is in neither is a returned group. `test_e13.py` already runs through the runner and is not listed.

Mechanical scan; a site reached through another name (an alias of `mod`) is not caught, so slot-8's own list may be longer, never shorter.

| Entry | Sites | Attributes set / functions called | Lines |
|---|---:|---|---|
| e01 | 1 | `SONG_IDS` (set) | 129 |
| e02 | 0 | none | - |
| e03 | 11 | `SONGS` (set), `edit_plan` (call), `measure` (call), `tension_index` (call) | 138,141,143,146,149,152,154,157,159,160,192 |
| e04 | 9 | `LEVELS` (set), `RESAMPLES` (set), `auc_row` (call), `folds` (call), `mg286_plans` (set), `negative_targets` (call) | 123,128,129,131,184,191,193,208,220 |
| e05 | 4 | `PER_CLASS` (set), `make_items` (call) | 95,96,151,164 |
| e06 | 14 | `CASES` (set), `SIZES` (set), `make_cases` (call), `refusal_class` (call) | 181,192,193,194,194,198,204,205,207,211,212,239,247,264 |
| e07 | 1 | `SONG_IDS` (set) | 187 |
| e08 | 6 | `N_CALIBRATION` (set), `RETRY_WAIT` (set), `script` (call) | 144,147,147,148,202,214 |
| e09 | 1 | `SEEDS` (set) | 108 |
| e10 | 1 | `request` (call) | 111 |
| e11 | 7 | `FIGURES` (set), `pools` (call), `tau` (call) | 83,83,84,86,86,124,128 |
| e14 | 5 | `discover` (call), `schedule` (call) | 133,138,140,144,224 |
| e15 | 4 | `canary` (call), `discover` (call) | 162,162,163,258 |
| e17 | 5 | `VARIANT_SET_SHA256` (set), `realise` (call) | 274,380,383,396,400 |
| e26 | 14 | `control_check` (call), `judge` (call), `plant_control` (call), `release_problems` (call) | 71,74,75,90,100,106,110,116,119,122,124,131,137,143 |
| e29 | 4 | `CASES` (set), `SONG_IDS` (set), `corpus` (set) | 135,147,175,176 |
| e31 | 1 | `album_briefs` (call) | 125 |
| e32 | 4 | `RESAMPLES` (set), `folds` (call) | 168,199,213,216 |
| e34 | 0 | none | - |
| e35 | 0 | none | - |
| e36 | 0 | none | - |
| e39 | 1 | `RESAMPLES` (set) | 101 |
| e41 | 0 | none | - |
| e42 | 3 | `RESAMPLES` (set) | 150,161,163 |
| e43 | 3 | `RESAMPLES` (set), `control_value` (set) | 33,156,160 |
| e44 | 7 | `NULL_SHUFFLES` (set), `control_column` (set), `fast_ratio` (call), `table_of` (call) | 138,140,141,204,244,246,265 |
| e46 | 0 | none | - |
| e47 | 1 | `RESAMPLES` (set) | 82 |
| e48 | 3 | `item_text` (call), `stored_arm` (call), `stored_facts` (call) | 134,142,146 |
| e49 | 2 | `seed_documents` (call) | 126,188 |
| e50 | 1 | `RESAMPLES` (set) | 152 |
| e51 | 9 | `PASS` (set), `SONG_SEEDS` (set), `category` (call), `kappa` (call), `reference` (set) | 79,117,119,142,145,148,149,150,152 |
| e52 | 17 | `BAR_P0` (set), `FOLLOW_BAR` (set), `SPLIT` (set), `correct` (call), `kappa` (call), `materialise` (call), `mde_binomial` (call), `relation` (call), `scored_result` (call), `upper_tail` (call) | 92,92,94,99,134,136,172,175,182,188,190,192,192,193,194,195,195 |
| e56 | 0 | none | - |
| e57 | 2 | `derangement` (call) | 188,189 |
| e58 | 1 | `variance_split` (call) | 177 |
| e59 | 6 | `HEADLINE` (set), `RESAMPLES` (set), `corpus` (set), `rank_auc` (call), `write_smf` (call) | 61,159,167,168,172,241 |
| e60 | 7 | `CASES` (set), `SONG_IDS` (set), `make_cases` (call) | 93,120,127,134,135,139,163 |
| e63 | 1 | `RESAMPLES` (set) | 36 |
| e64 | 2 | `SONGS` (set), `rebuild` (call) | 186,188 |
| e65 | 1 | `BRIEFS` (set) | 119 |

Total: 159 sites in 41 files.
