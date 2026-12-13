# Research: MG-3545

- **R1 random looseness.** `kit.py` draws with Python's `random.Random(seed).randint`. The repository already has the same generator (`analysis/py_random.h`, MG-929): `randint(-n, n)` is `randbelow(2n + 1) - n`. The draws happen note by note in the order of the sections, so the reader must keep that order exactly.
- **R2 numbers.** Steps are decimals in Python (64-bit). C++ `double` gives the same results when the operations stand in the same order. Ticks are cut off, not rounded.
- **R3 errors.** `build_song.py` leaves the part of a line before a mistake in place. The reader does the same, so that a faulty text also gives the same notes.
- **R4 where.** The reader needs the score, the scales, the file reader and the random numbers of the analysis unit. `src/composer/` may already use all of these; `src/midi/` may not use the analysis unit, which itself uses `src/midi/`. Both are free of Qt.
- **R5 two drums on one key** never occur in the drum table, so a key names its lane.
- **R6 channels.** The 17 or more pitched lanes share 15 channels in `lanes.py`. The score keeps these numbers; how the app plays them is MG-3544.
