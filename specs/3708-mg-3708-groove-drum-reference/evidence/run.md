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

Reference: 39 funk beat files by 4 drummers, 562 windows. Funk 200 share of windows outside the Groove funk P5-P95
(descriptive, not a target): syncopation 0.379, onset_entropy 0.359, lhl_syncopation 0.201, pattern_similarity 0.634,
groove_consistency 0.500, density_consistency 0.342, meter_coherence 0.001, diversity 0.813, measured_swing_ratio 0.000
(Groove funk has it known in only 61 of 562 windows).
