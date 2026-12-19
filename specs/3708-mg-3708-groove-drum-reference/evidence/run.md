# MG-3708 real run (2026-12-18, offline, MidiGenesis-tmp/groove-run; nothing from the dataset is committed)

Binaries: slot-4 Release build of fbdc2750b (copied to MidiGenesis-tmp/groove-run/bin-fbdc2750b before use).

| Step | Result | Time |
|---|---|---|
| groove-reference list | 290 beat files listed (funk 41, soul 12, hiphop 30, rock 207); 40 eval_session files excluded | 0.06 s |
| batch Groove (--part drums --drum-map groove-roland-to-gm.tsv --window-bars 4 --jobs 4) | 2,506 rows: 2,455 windows, 51 files shorter than one window (funk 2, hiphop 2, rock 47); 207 partial windows skipped; 24,868 notes dropped by the map (22 and 26) | 14.7 s |
| batch funk 200 (--part drums --window-bars 4 --jobs 4) | 3,598 windows, 0 failed, 118 partial windows skipped | 23.0 s |
| groove-reference stats | resources/analysis/statistics/groove-drum-reference-v1.json | 4.9 s |
| stats rerun into stats2.json | byte-identical | |

Inputs: research-datasets.md sha256 8e341126f07e0122dab5a953255d585d827e8b2a9896cae3554d6bc61324006f; zip
651cbc524ffb891be1a3e46d89dc82a1cecb09a57c748c7b45b844c4841dcc1e; map dd2ce5075e5194905ee60bdc987225d0e80142dec5476278bb9ac7ffe30e567b;
funk 200 status.tsv ad54fd92fb0bde66fb36b2dfb4ecbfb1c77392db60dee284b57052bf972b03ae; scorer b53317a87c9a184411e7f8bdd428d043e091ca792f20e5c5526cf38740bd5565.
Statistics file sha256: c1374abfb5ec7aaadb5a23d20abe0bfacbfb0a6e55e94365c42766aa36f166f8. Scan before commit: no '.mid', '/' or '\' anywhere in the file (no path, file name or per-window value).

Reference (research wording): compared with 39 funk beats played by 4 session drummers in the Groove MIDI Dataset
(Gillick et al. 2019, CC BY 4.0; S1265). Limits beside every number: (a) 4 drummers is a very small reference; (b) human
performance versus composed (quantised) charts. No pass/fail and no score is built from it. Not shown to Music until v4's
edit passes and blind set are hashed. Membership: 53 info.csv funk beats, 12 eval_session repeats excluded, 41 listed,
2 shorter than one 4-bar window, 39 scored (research.md R8).

Share of funk 200 windows outside the Groove funk P5-P95, all 9 metrics (descriptive, with the two limits above):
syncopation 0.379, onset_entropy 0.359, lhl_syncopation 0.201, pattern_similarity 0.634, groove_consistency 0.500,
density_consistency 0.342, meter_coherence 0.001, diversity 0.813, measured_swing_ratio not applicable (unknown on 89% of reference windows). Intervals are file-cluster bootstrap CIs, rough (files within only 4 drummers).

The committed file (6b5453d0f) predates the research rulings; it is regenerated with the membership count, citation
wording, limits, visibility and the rough label once builds may run again (T019).

## Regeneration with research's fixes (2026-12-18, binaries of cfcda04f7, merged main 3e387cdcd2)

- List rerun: byte-identical beat list; the counts now carry the membership steps (53, -12, 41, -2, 39).
- Both batches rerun with the merged scorer: every rhythm cell identical to the first run (only scorer_sha256 differs).
- Statistics rerun byte-identical; file sha256 baaf944043b7d7cd7005db97630ac65b21aa1a7fd02091f54fed4bc6cabe6a10; no path or file name.
- Reference windows per drummer: drummer1 9 files / 128 windows, drummer5 1 / 31, drummer7 10 / 58, drummer8 19 / 345.
- "mostly one drummer" (share moves by more than 0.10 without drummer8): syncopation (-0.103), lhl_syncopation
  (+0.240), pattern_similarity (+0.105), groove_consistency (-0.119), diversity (+0.168). Not labelled: onset_entropy,
  density_consistency, meter_coherence. measured_swing_ratio: not applicable (unknown on 89% of reference windows).
