# Contract: ENDING

Grammar: section item `"ENDING" , ( "HIT" , [ "AT" , "BEAT" , beat ] | "FADE" , [ Integer , ( "BARS" | "BAR" ) ] )`.
Codes: mgl.sem.ending_not_last (error), mgl.sem.range, mgl.sem.contradiction; compile note mgl.compile.ending.
Canonical format: `ENDING HIT` (the beat is written when the plan gives it), `ENDING HIT AT BEAT 3`, `ENDING FADE 2 BARS` (the length is written when the plan gives it; `ENDING FADE` alone means 2 bars).
