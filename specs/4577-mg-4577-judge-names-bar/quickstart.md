# Quickstart: check MG-4577

1. `ctest -R "mg4577|factory_judge"`: made-up songs with one fault each; named bars equal the planted ones.
2. Post-process a synthetic factory song with a 3-second silence from the start of bar 9 at tempo 120: its record has `"where": "bars 9 to 10"` at the finding and at the reason.
3. Compare the record with one of the program before: only the new fields differ.
4. Prove a song record from before the feature again with `factory reprove`: no difference.
