# Quickstart: MG-4153

At the combined build: `ctest -R "mg4153|r8_441"` through the test pool.
- `core.mg4153_phrase_end_engine.direct`: 8 engines x 5 seeds close at 4 of 4 declared ends in their own notes.
- `core.mg4153_phrase_end_engine.planted`: with the phrase ends removed each engine misses at least one end.
- `core.mg4153_phrase_end_engine.ignoring`: a told-but-ignoring engine is reported; its compiled notes still close.
