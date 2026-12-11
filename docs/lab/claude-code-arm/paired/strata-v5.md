# Paired v5 samples: T-CLI strata columns (Codex 11.7.77 item 4)

Written 2026-12-11 (EST) by a research agent. Doc-only: no binary run, no provider call, holdout paths pruned.

Two columns were added at the end of `sample-80-uniform.tsv` and `sample-80-failure.tsv`. All existing columns and rows are unchanged. The pre-edit sha256 values were:
- uniform: 28549f77c00ff3fffa6d4f36ca7dbcd40280cbec33d4d8147463a144b4fae43f
- failure: b8cc65669e61a58135f2d0059e34d0e9c597005c2db0857162c5599de0e61023

## Column rules

**`dropped_role`** (yes, no or unknown). Source: `out/claude-code-arm/tcrit/truncation-join.tsv`, joined on `cell_key`. All 160 sample rows join; every joined row has `join_status` ok.

- **yes:** the API song has at least one generation-phase answer that stopped at `max_tokens`. Under register item 56, as corrected on 2026-12-11, that role's model contribution was discarded (quarantine.md A5).
- **no:** the song has no truncated role answer. This covers three cases: no role ran because the plan failed; the bench cells, which have no roles (`role` is `-`); and kept songs whose role answers all ended normally.
- **unknown:** for a cell missing from the join, or a join that is not ok. There are none.
- **Why "unknown where roles are inferred" is not applied literally:** every aisong role assignment is inferred from counts and order (truncation.md §1, §6), so the literal rule would mark every aisong row unknown. The yes/no answer does not depend on that inference, because the plan/role boundary is fixed by the plan-attempt count, and that count passed the wire-count check on all 829 cells. Only the role's name is inferred.
- **Where the uncertainty remains:** on the tools-off lines (O, P2, P1, P5) the `turns` check is empty. Every sampled cell there has 0 truncated answers, so the "no" holds whatever the role assignment.

**`minor_engine_exposure`** (yes, no or unknown):

- **yes:** the API song's MGL uses `ENGINE ambient_texture`, and either the key is minor (MINOR, AEOLIAN, DORIAN, PHRYGIAN, LOCRIAN) or a HARMONY map holds a minor or diminished chord. The binary must also be built before MG-1108 (`9c14817f0`), and every sampled binary is (frozen 3190b5597, reserve 8555d5e46, v2 65bcd68d7, p1 0a05f7f21, x38 17c4a82bd; quarantine.md B4).
- **Where the MGL is read from:**
  - bench cells: `MidiGenesis-out/<lane_folder>/mgl/<arm>_<prompt>_<seed>.mgl`;
  - aisong cells: the last plan answer in `<lane_folder>/checkpoint.jsonl`. No sampled aisong checkpoint contains `ambient_texture` in any answer, including role proposals.
- **no:** a failed cell (no song), or a song without `ambient_texture`.
- **unknown:** a kept song whose MGL was not found. There are none.
- **Approximation:** the chord test does not check that the ambient track plays in the sections that hold the minor chords.

## Counts per stratum

### sample-80-uniform.tsv

| Stratum | Cells | failed | dropped_role yes / no / unknown | minor_engine_exposure yes / no / unknown |
|---|---|---|---|---|
| M0/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| M1/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| M1c/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| M2/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| M3/aisong | 2 | 0 | 2 / 0 / 0 | 0 / 2 / 0 |
| M4/aisong | 2 | 2 | 0 / 2 / 0 | 0 / 2 / 0 |
| M6a/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| M6b/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| O/aisong-O | 2 | 0 | 0 / 2 / 0 | 0 / 2 / 0 |
| O/aisong-Omin | 2 | 0 | 0 / 2 / 0 | 0 / 2 / 0 |
| P1/aisong | 3 | 1 | 0 / 3 / 0 | 0 / 3 / 0 |
| P2/aisong-O | 2 | 0 | 0 / 2 / 0 | 0 / 2 / 0 |
| P2/aisong-Omin | 2 | 0 | 0 / 2 / 0 | 0 / 2 / 0 |
| P3/claude-direct-mgl | 3 | 2 | 0 / 3 / 0 | 0 / 3 / 0 |
| P3/claude-tools | 3 | 0 | 0 / 3 / 0 | 1 / 2 / 0 |
| P5/aisong-N | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| P5/aisong-T | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| R-1/claude-tools | 2 | 2 | 0 / 2 / 0 | 0 / 2 / 0 |
| R-2/claude-direct-mgl | 2 | 1 | 0 / 2 / 0 | 0 / 2 / 0 |
| R-3/aisong-C3 | 2 | 0 | 2 / 0 / 0 | 0 / 2 / 0 |
| R-4/aisong-Chigh | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| R-4/aisong-Clow | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| R-5/claude-direct-mgl | 4 | 2 | 0 / 4 / 0 | 0 / 4 / 0 |
| R-6/aisong-C4 | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| RP031/aisong-c | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| RP031/aisong-c2 | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| RP031/claude-direct-mgl | 4 | 3 | 0 / 4 / 0 | 0 / 4 / 0 |
| RP031/claude-tools | 1 | 1 | 0 / 1 / 0 | 0 / 1 / 0 |
| RR-1/claude-direct-mgl | 2 | 0 | 0 / 2 / 0 | 0 / 2 / 0 |
| RR-1/claude-tools | 2 | 1 | 0 / 2 / 0 | 0 / 2 / 0 |
| RR-2/claude-tools | 2 | 2 | 0 / 2 / 0 | 0 / 2 / 0 |
| RR-3/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| RR-4/claude-direct-mgl | 4 | 3 | 0 / 4 / 0 | 0 / 4 / 0 |
| RR-5/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| RR-6B/claude-tools | 2 | 2 | 0 / 2 / 0 | 0 / 2 / 0 |
| T1/claude-direct-mgl | 2 | 1 | 0 / 2 / 0 | 0 / 2 / 0 |
| T1/claude-tools | 2 | 0 | 0 / 2 / 0 | 0 / 2 / 0 |
| T1b-L1/claude-tools | 1 | 0 | 0 / 1 / 0 | 1 / 0 / 0 |
| T1b-L2/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-L3/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-L4/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-L5/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-L6/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-ext-P41@12/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-ext-P41@6/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-ext-P42@6/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T2/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| X38-MG286/claude-direct-mgl | 2 | 0 | 0 / 2 / 0 | 0 / 2 / 0 |
| X38-MG286/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| **total** | 80 | 23 | 17 / 63 / 0 | 2 / 78 / 0 |

minor_engine_exposure = yes:

- `P3|P3-33|claude-tools|P022|s33`: ambient_texture; major key; minor chords C#m7,G#m7; built frozen 3190b5597 bin-root (before MG-1108 9c14817f0). MGL: `MidiGenesis-out/rc1-supp/RRX/P3-33/mgl/claude-tools_P022_33.mgl`.
- `T1b-L1|T1b-L1|claude-tools|P012|s4`: ambient_texture; key KEY F#_MINOR; minor chords Bm,C#m,F#m; built frozen 3190b5597 bin-root (before MG-1108 9c14817f0). MGL: `MidiGenesis-out/midi/T1b-L1/mgl/claude-tools_P012_4.mgl`.

### sample-80-failure.tsv

| Stratum | Cells | failed | dropped_role yes / no / unknown | minor_engine_exposure yes / no / unknown |
|---|---|---|---|---|
| M0/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| M1/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| M1c/aisong | 1 | 1 | 0 / 1 / 0 | 0 / 1 / 0 |
| M2/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| M3/aisong | 2 | 0 | 2 / 0 / 0 | 0 / 2 / 0 |
| M4/aisong | 2 | 0 | 2 / 0 / 0 | 0 / 2 / 0 |
| M6a/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| M6b/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| O/aisong-O | 2 | 1 | 0 / 2 / 0 | 0 / 2 / 0 |
| O/aisong-Omin | 2 | 0 | 0 / 2 / 0 | 0 / 2 / 0 |
| P1/aisong | 3 | 0 | 0 / 3 / 0 | 0 / 3 / 0 |
| P2/aisong-O | 2 | 1 | 0 / 2 / 0 | 0 / 2 / 0 |
| P2/aisong-Omin | 2 | 0 | 0 / 2 / 0 | 0 / 2 / 0 |
| P3/claude-direct-mgl | 3 | 2 | 0 / 3 / 0 | 0 / 3 / 0 |
| P3/claude-tools | 3 | 1 | 0 / 3 / 0 | 0 / 3 / 0 |
| P5/aisong-N | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| P5/aisong-T | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| R-1/claude-tools | 2 | 2 | 0 / 2 / 0 | 0 / 2 / 0 |
| R-2/claude-direct-mgl | 2 | 2 | 0 / 2 / 0 | 0 / 2 / 0 |
| R-3/aisong-C3 | 2 | 0 | 2 / 0 / 0 | 0 / 2 / 0 |
| R-4/aisong-Chigh | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| R-4/aisong-Clow | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| R-5/claude-direct-mgl | 4 | 4 | 0 / 4 / 0 | 0 / 4 / 0 |
| R-6/aisong-C4 | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| RP031/aisong-c | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| RP031/aisong-c2 | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| RP031/claude-direct-mgl | 4 | 4 | 0 / 4 / 0 | 0 / 4 / 0 |
| RP031/claude-tools | 1 | 1 | 0 / 1 / 0 | 0 / 1 / 0 |
| RR-1/claude-direct-mgl | 2 | 1 | 0 / 2 / 0 | 0 / 2 / 0 |
| RR-1/claude-tools | 2 | 1 | 0 / 2 / 0 | 0 / 2 / 0 |
| RR-2/claude-tools | 2 | 2 | 0 / 2 / 0 | 0 / 2 / 0 |
| RR-3/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| RR-4/claude-direct-mgl | 4 | 4 | 0 / 4 / 0 | 0 / 4 / 0 |
| RR-5/aisong | 1 | 0 | 1 / 0 / 0 | 0 / 1 / 0 |
| RR-6B/claude-tools | 2 | 2 | 0 / 2 / 0 | 0 / 2 / 0 |
| T1/claude-direct-mgl | 2 | 2 | 0 / 2 / 0 | 0 / 2 / 0 |
| T1/claude-tools | 2 | 1 | 0 / 2 / 0 | 1 / 1 / 0 |
| T1b-L1/claude-tools | 1 | 1 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-L2/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-L3/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-L4/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-L5/claude-tools | 1 | 0 | 0 / 1 / 0 | 1 / 0 / 0 |
| T1b-L6/claude-tools | 1 | 0 | 0 / 1 / 0 | 1 / 0 / 0 |
| T1b-ext-P41@12/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-ext-P41@6/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T1b-ext-P42@6/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| T2/aisong | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| X38-MG286/claude-direct-mgl | 2 | 0 | 0 / 2 / 0 | 0 / 2 / 0 |
| X38-MG286/claude-tools | 1 | 0 | 0 / 1 / 0 | 0 / 1 / 0 |
| **total** | 80 | 33 | 17 / 63 / 0 | 3 / 77 / 0 |

minor_engine_exposure = yes:

- `T1|T1-s3|claude-tools|P022|s3`: ambient_texture; major key; minor chords C#m7,F#m7,G#m7; built frozen 3190b5597 bin-root (before MG-1108 9c14817f0). MGL: `MidiGenesis-out/midi/T1-s3/mgl/claude-tools_P022_3.mgl`.
- `T1b-L5|T1b-L5|claude-tools|P012|s4`: ambient_texture; key KEY F#_MINOR; minor chords Bm,C#m,F#m; built frozen 3190b5597 bin-root (before MG-1108 9c14817f0). MGL: `MidiGenesis-out/midi/T1b-L5/mgl/claude-tools_P012_4.mgl`.
- `T1b-L6|T1b-L6|claude-tools|P001|s4`: ambient_texture; key KEY D_MINOR; minor chords Dm,Gm; built frozen 3190b5597 bin-root (before MG-1108 9c14817f0). MGL: `MidiGenesis-out/midi/T1b-L6/mgl/claude-tools_P001_4.mgl`.

## Notes

- **dropped_role:** every yes is a kept aisong song on an M line, R-3, R-4 C-high, R-6, RP031 c/c2, RR-3, RR-5 or T2 (t400). This matches quarantine.md A5.
  - The tools-off lines O, P1, P2 and P5 and the bench cells are all no.
  - The failure sample has the same yes count as the uniform sample (17).
- **minor_engine_exposure:** 2 uniform and 3 failure rows are yes, all claude-tools bench cells.
  - Same-binary pairs (protocol v5 §3) are not affected. A pair whose CLI side runs 69bdf1c16, which includes the fix, is cross-build for these rows: exclude them from pitch metrics or recompute both sides on one build (quarantine.md B4).
- **The cross-line brief association is descriptive only.** The exposed rows group by brief across lines:
  - P012 seed 4 in T1b-L1 and T1b-L5;
  - P022 in P3 (seed 33) and T1 (seed 3);
  - P001 seed 4 in T1b-L6.
  
  The yes rows of dropped_role likewise follow the line and its role limit, not the brief. These are counts in two samples of 80. They support no test or rate, and a brief-level effect is neither claimed nor ruled out (compare truncation.md: per-brief truncation counts do not carry over between lines at this size).
