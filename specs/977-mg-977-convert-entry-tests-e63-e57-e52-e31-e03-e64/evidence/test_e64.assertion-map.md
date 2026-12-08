old: tests/r6/e64/test_e64.py assertions: 33 new: tests/r6/e64/test_e64.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws))

Subject: `mg_evidence entry describe|analyze --entry E64` (subprocess), fed the recorded run folders of
tests/r6/e64/recorded/ (recorded through the runner's own Context on a planted root of 2 development songs), and the
bounded real dry run in tests/r6/e64/test_e64_dry_run.cpp. New source for map-lint:
`tests/r6/e64/test_e64.cpp;tests/r6/e64/test_e64_dry_run.cpp`. Counting rule (FR-003): every `c.expect(` and `assert` site.
Retired ids (kRetired in test_e64.cpp): the pure-function checks of the old Python helpers (smf.write round trip,
rebuild with unchanged notes), which the C++ analysis no longer has; the SMF writer is tested by the studio smf suites
(MG-919).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 93 | "release (new: simulated studio assert; the recorded calls are release midigenesis_ws)" | analysis | E64-B00 | equivalent |
| 147 | "bounded dry run: the planted analysis has the line to bound (new: SONGS and KINDS test overrides in place of the source edit)" | analysis | E64-190 | equivalent |
| 155 | "(multi-line condition)" | analysis | E64-196 | exact |
| 159 | "bounded dry run: violations over 2 songs, each with its crossing" | analysis | E64-198 | exact |
| 165 | "bounded dry run: the SMF crossing's format loss is described" | analysis | E64-200 | exact |
| 167 | "bounded dry run: null + one perturbation cell per song observed (new: null + the transposition cells per song (KINDS override))" | analysis | E64-202 | equivalent |
| 171 | "bounded dry run: perturbations.json records seeds, kinds, expected metrics and the card-named inputs" | analysis | E64-204 | exact |
| 175 | "bounded dry run: per song 3 exports and 6 analyses (base, project, 2 SMF, identity, 1 cell) (new: 6 exports and 16 analyses on the bounded kinds)" | analysis | E64-206 | equivalent |
| 183 | "E64 sizes, kinds, strengths and seed (new: describe)" | analysis | E64-001 | equivalent |
| 185 | "expected metrics listed per kind before the run" | analysis | E64-002 | exact |
| 187 | "smf.write round trip: read(write(read(x))) == read(x) (new: retired pure-function check)" | analysis | E64-smf-round-trip | equivalent |
| 188 | "rebuild with unchanged notes is identity (new: retired pure-function check)" | analysis | E64-rebuild-identity | equivalent |
| 208 | "US1-1 support, 0 null movers over 2 songs" | analysis | E64-010 | exact |
| 210 | "2 songs x (1 null + 9 perturbation cells), all observed" | analysis | E64-012 | exact |
| 212 | "counts (new: the format-loss counts of the SMF crossing)" | analysis | E64-014 | equivalent |
| 216 | "perturbations.json with the card-named inputs is written before any arm runs" | analysis | E64-016 | exact |
| 219 | "cells.json names the frozen perturbations.json sha256" | analysis | E64-018 | exact |
| 221 | "check: no interval, no p" | analysis | E64-020 | exact |
| 225 | "US2-1 graded transposition: monotone share 1 and a positive Spearman" | analysis | E64-030 | exact |
| 228 | "US2-3 an expected metric that never moves" | analysis | E64-032 | exact |
| 230 | "US2-2 unexpected movers named per kind" | analysis | E64-034 | exact |
| 232 | "perturbations.json: kinds, strengths, seeds" | analysis | E64-040 | exact |
| 235 | "displacement moves the stated share of the 64 pitched notes; drums keep their pitches (new: 3, 10, 19 of main-01's pitched notes)" | analysis | E64-042 | equivalent |
| 238 | "transposition moves the top voice (32 notes)" | analysis | E64-044 | exact |
| 239 | "every written song is kept" | analysis | E64-046 | exact |
| 243 | "US1-2 null mover named" | analysis | E64-050 | exact |
| 247 | "a known -> unknown change under the SMF round trip is a move" | analysis | E64-053 | exact |
| 251 | "a crossing move that is neither unknown nor card-named is a violation" | analysis | E64-056 | exact |
| 256 | "without metric cards only unknown values are format loss" | analysis | E64-059 | exact |
| 260 | "writer identity that moves a metric -> writer_moved cells, not_estimable" | analysis | E64-060 | exact |
| 265 | "crash excluded and listed" | analysis | E64-063 | exact |
| 267 | "no analyze/export -> not_estimable after the catalog, coverage for every cell" | analysis | E64-066 | exact |
| 273 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E64-180 | equivalent |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e64)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 186: rebuild unneeded: retired pure-function check (E64-rebuild-identity): the rebuild is `studio lab perturb` (MG-919), covered by its C++ tests
site 188: SONGS unneeded: the SONGS test override (main-01, main-02) is passed to `entry analyze`
