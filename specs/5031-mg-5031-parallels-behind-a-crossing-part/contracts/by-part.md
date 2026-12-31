# Contract: a parallel found by part (MG-5031)

`studio theory check --rules metric.voice.parallel_fifths --json` on C4 to D4, G4 to A4 and E4 to C5 in tracks 0, 1 and 2:

    {"rule_id": "metric.voice.parallel_fifths", "tick": 960, "tracks": [0, 1], "voices": ["r1", "r0"],
     "evidence": {..., "by_part": true, "ranks": [1, 0], "ranks_before": [2, 0]}}

`observations` is as before. Older readers that don't know `by_part` see an ordinary finding.
