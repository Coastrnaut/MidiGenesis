# MG-3706 variant timing (T016, SC-008)

2026-12-18, Windows x64 Release build of 409147f006 (copied out of the build tree), `studio range variants --seeds 1
--genre-median 64 --jobs 8` over 600 synthetic MIDI files (one committed fixture, `tests/daw/fixtures/fresh_export/song.mid`,
made distinct by an ignored trailing chunk), 11 operators C0-C10: 6,600 rows, all `ok`, in 46.1 s wall time while a
full-preset build ran at -j 8 on the same machine. SC-008's bound is 10 minutes; met.

The synthetic inputs and outputs stayed in the session scratch folder and are not committed.
