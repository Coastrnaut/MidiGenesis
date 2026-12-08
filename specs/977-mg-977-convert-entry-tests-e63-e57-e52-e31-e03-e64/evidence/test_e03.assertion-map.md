old: tests/r6/e03/test_e03.py assertions: 40 new: tests/r6/e03/test_e03.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws))

Subject: `mg_evidence entry describe|analyze --entry E03` (subprocess), fed the recorded run folders of
tests/r6/e03/recorded/ (recorded through the runner's own Context on a planted root of 6 development songs, 11 MB), and
the bounded real dry run in tests/r6/e03/test_e03_dry_run.cpp. New source for map-lint:
`tests/r6/e03/test_e03.cpp;tests/r6/e03/test_e03_dry_run.cpp`. Counting rule (FR-003): every `c.expect(` and `assert` site.
The recorded cases hold 6 songs instead of 24 (size of the recordings), so the counts and p values of lines 178-191 are
checked at n 6 (p 2^-6, 384 plans, 1152 realisations): equivalent rows. Retired ids (kRetired in test_e03.cpp): the old
pure-function checks of the analysis helpers (edit_plan per parameter, the probe tracks, measure, tension_index), which
the step list no longer has: the plan edits are `studio plan set` (studio plan suites) and the measures are part of the
C++ analysis graded by the cases.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 82 | "release (new: simulated studio assert; the recorded calls are release midigenesis_ws, each dumped)" | analysis | E03-013 | equivalent |
| 86 | "mid (new: simulated studio assert on export --format mid; the recorded realisations)" | analysis | E03-013 | equivalent |
| 117 | "PARAM velocity (new: retired: simulated plan text check, the edit is studio plan set)" | analysis | E03-edit-velocity | equivalent |
| 120 | "E03_SWING (new: retired: simulated plan text check, the probe track is studio plan set)" | analysis | E03-probe-swing | equivalent |
| 131 | "FR-002 grid: 5 x 24 x 11 x 3 and 3 x 3 x 24 x 3" | analysis | E03-001 | exact |
| 134 | "the 3 seeds are the first run seeds of the fixture manifest" | analysis | E03-002 | exact |
| 136 | "fractional levels on the grid" | analysis | E03-003 | exact |
| 142 | "energy: every section, ramps replaced (new: retired pure-function check)" | analysis | E03-edit-energy | equivalent |
| 144 | "TENSION on every section (new: retired pure-function check)" | analysis | E03-edit-tension | equivalent |
| 147 | "density on every ENGINE track only (new: retired pure-function check)" | analysis | E03-edit-density | equivalent |
| 149 | "velocity on the drum track (new: retired pure-function check (velocity on the drum track: the C++ measure, graded by the cases))" | analysis | E03-measure-velocity | equivalent |
| 152 | "a song without drums gets the probe drum track () (new: retired pure-function check)" | analysis | E03-probe-drums | equivalent |
| 155 | "swing: probe track appended (new: retired pure-function check (the swing probe track: the C++ measure, graded by the cases))" | analysis | E03-measure-swing | equivalent |
| 157 | "interaction arm sets both (new: retired pure-function check)" | analysis | E03-edit-cross | equivalent |
| 159 | "swing: off-beat beat fraction of the probe track (new: fractional levels; the swing measure is graded by the cases)" | analysis | E03-003 | equivalent |
| 161 | "velocity: drum channel (new: probe tracks counted; the drum channel is the C++ measure)" | analysis | E03-018 | equivalent |
| 163 | "tension index rises with D, R and V (new: retired pure-function check)" | analysis | E03-tension-index | equivalent |
| 178 | "US1-1 all monotone -> support, p 2^-24 (new: p 2^-6 over 6 songs)" | analysis | E03-010 | equivalent |
| 180 | "the result passes the runner's check (one primary p, ids, no adjusted value)" | analysis | E03-011 | exact |
| 181 | "MDE at n 24 near the entry's 0.74 (new: MDE at the achieved n 6)" | analysis | E03-012 | equivalent |
| 183 | "catalog + 3960 + 648 realisations (new: catalog + 384 plans + 1152 realisations)" | analysis | E03-013 | equivalent |
| 184 | "per-song.json: 5 x 24 units (new: 5 x 6 units)" | analysis | E03-014 | equivalent |
| 186 | "secondary ids" | analysis | E03-015 | exact |
| 188 | "US2-1 planted interaction 8/4 = 2 (new: over 6 songs)" | analysis | E03-016 | equivalent |
| 189 | "no dead zone: RT-C16-2 not upheld" | analysis | E03-017 | exact |
| 191 | "probe tracks counted (swing always, velocity for songs without drums) (new: no song of the 6 lacks drums)" | analysis | E03-018 | equivalent |
| 196 | "US1-2 flat parameter -> null naming it" | analysis | E03-020 | exact |
| 199 | "US1-3 reversed -> contrary" | analysis | E03-023 | exact |
| 201 | "US1-4 dead zones block support; share 0.4 > 0.25 upholds RT-C16-2" | analysis | E03-026 | exact |
| 206 | "crash excluded, counted and listed" | analysis | E03-029 | exact |
| 209 | "a refused realisation is an unobserved cell" | analysis | E03-032 | exact |
| 212 | "no export -> not_estimable after the catalog" | analysis | E03-035 | exact |
| 214 | "FR-006 runner fallback -> sign test" | analysis | E03-038 | exact |
| 220 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E03-180 | equivalent |
| 222 | "FR-009 the analysis never names the holdout (new: the step list's text)" | analysis | E03-181 | equivalent |
| 241 | "bounded dry run: the planted analysis has the line to bound (new: SONGS and SEEDS test overrides in place of the source edit)" | analysis | E03-190 | equivalent |
| 255 | "(multi-line condition)" | analysis | E03-196 | exact |
| 261 | "bounded dry run: 5 parameters x 2 songs" | analysis | E03-200 | exact |
| 262 | "bounded dry run: swing, velocity and density follow the set value on this build" | analysis | E03-202 | exact |
| 265 | "bounded dry run: 128 realisations" | analysis | E03-204 | exact |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e03)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 138: edit_plan unneeded: retired pure-function check (kRetired E03-edit-energy): the plan edits are `studio plan set`, covered by the studio plan suites; the recorded cases grade the edited plans
site 141: edit_plan unneeded: retired pure-function check (kRetired E03-edit-tension): the plan edit is `studio plan set`, covered by the studio plan suites
site 143: edit_plan unneeded: retired pure-function check (kRetired E03-edit-density): the plan edit is `studio plan set`, covered by the studio plan suites
site 146: edit_plan unneeded: retired pure-function check (kRetired E03-edit-velocity): the plan edit is `studio plan set`, covered by the studio plan suites
site 149: edit_plan unneeded: retired pure-function check (kRetired E03-probe-drums): the probe drum track is part of `studio plan set`; E03-018 counts the probe tracks of the recorded cases
site 152: edit_plan unneeded: retired pure-function check (kRetired E03-probe-swing): the swing probe track is part of `studio plan set`; E03-018 counts it on the recorded cases
site 154: edit_plan unneeded: retired pure-function check (kRetired E03-edit-cross): the interaction arm is two `studio plan set` edits, graded by the recorded cases
site 157: measure unneeded: retired pure-function check (kRetired E03-measure-swing): the swing measure is the C++ analysis, graded by the recorded cases (E03-003)
site 159: measure unneeded: retired pure-function check (kRetired E03-measure-velocity): the drum-channel velocity measure is the C++ analysis, graded by the recorded cases (E03-018)
site 160: tension_index unneeded: retired pure-function check (kRetired E03-tension-index): the tension index is the C++ analysis, graded by the recorded cases
site 192: SONGS unneeded: the SONGS test override (six recorded songs, kSongs) replaces the module edit; E03-020 and the US1/US2 rows run on it
