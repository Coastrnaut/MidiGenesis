# MG-632 listening-loop fixtures (synthetic)

What this is: synthetic listening-loop fixtures: placeholder clips and a hand-written answer key.
How to run it: nothing to run here; the test `core.preference_loop` reads them (run with `ctest --preset
windows-msvc-release`).

Everything here is a labelled synthetic test fixture. No one listened to anything:

- `clips/*.clip` are placeholder bytes written for the test (not audio, not music).
- `key.json` is a hand-written answer key (4 variants, 6 pairs, 2 repeated pairs with sides swapped).
- `sheet-synthetic.csv` carries provenance `synthetic-test`; its choices were written by hand to give a known
  oracle (v1 wins all 4 of its comparisons; trial 7 repeats trial 1 consistently, trial 8 repeats trial 2
  inconsistently, so the consistency rate is 1 of 2). It is never owner listening and is never imported into a song.
- `sheet-blank.csv` is the unrated sheet; `sheet-bad-provenance.csv` and `sheet-other-package.csv` are refusal cases.

The key lives beside the sheets here only because these are test fixtures; a real package keeps the key outside the
listening folder (`midigenesis listen package` refuses a key path inside it).
