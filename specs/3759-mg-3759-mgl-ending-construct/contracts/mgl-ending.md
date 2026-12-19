# Contract: ENDING

Grammar: section item `"ENDING" , ( "HIT" , [ "AT" , "BEAT" , beat ] | "FADE" , [ Integer , ( "BARS" | "BAR" ) ] )`.
Codes: mgl.sem.ending_not_last (error), mgl.sem.range, mgl.sem.contradiction; compile note mgl.compile.ending.
Canonical format: `ENDING HIT` (beat 1 omitted), `ENDING HIT AT BEAT 3`, `ENDING FADE 2 BARS` (always written).
