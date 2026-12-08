old: tests/r6/e60/test_e60.py assertions: 24 new: tests/r6/e60/test_e60.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence)

Subject: `mg_evidence entry describe|step|analyze --entry E60` (subprocess), fed recorded run folders written call by
call in the order of the thin step list scripts/experiments/e60/analysis.py (`entry step --step cases`, per workspace
the import as the runner's setup attempt in steps.json, per case `studio info`, `studio snapshot` kept as
inputs/<case>.song.json, `entry step --step plan`, the intervening and the target `studio edit apply`); the repository's
runner (scripts/experiments/run_experiment.py, freeze.py) as subprocesses for the dry run. No residual file: every
baseline and fresh-scan site is unneeded (below). The small case set is the planted root
tests/r6/e60/fixtures/root-small (the old make_cases(["main-01", "main-04"], 2) output, P) with SONG_IDS and PER_CLASS
overridden in test mode; the registered scripts/experiments/e60/cases.json is only read. Real-shaped reply bodies: the
M9 captures tests/evidence/entries/m9/real (info, snapshot, song, edit_apply, edit_apply_refused). Counting rule (spec
FR-003): every `c.expect(` call site (19) and `assert` statement (4, the old Sim) of the old file; ids follow the old
execution order (the Sim asserts first run inside the first run()). planted: 5 (the old Sim keyword plants:
stale_commits=True, refuse_control=1, crash=<first stale_disjoint case>, import_fails="main-04", one_note="main-01"),
each kept as a planted run folder with the same plants.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 41 | `def check(self, *a)` stub of the simulated studio (MG-981 T034, the MG-966 site rule of evidence/map-coverage.md; now: no assertion, fake studio removed, retired as `kRetired` in test_e60.cpp) | sim | E60-041 | equivalent |
| 122 | "cases.json is the frozen output of make_cases()" | frozen | E60-001 | equivalent |
| 124 | "120 cases: 8 workspaces x 3 classes x 5" | frozen | E60-002 | equivalent |
| 128 | "class order randomised per workspace" | frozen | E60-003 | exact |
| 48 | assert config == "release" and seed == 20261203 and Path(source).is_file() | host | E60-004 | equivalent |
| 58 | assert config == "release" and program == "midigenesis_ws" | host | E60-005 | equivalent |
| 69 | assert args[:2] == ["edit", "apply"] | host | E60-006 | equivalent |
| 72 | assert op["op"] == "modify" and op["note"] in w["notes"] and op["note"] != 10 and op["velocity"] != w["notes"][op["note"]] | host | E60-007 | equivalent |
| 148 | "US1-1 design holds: stale refused, control committed" | stale-base | E60-008 | exact |
| 151 | "refusal codes per class and counts per workspace" | stale-base | E60-009 | exact |
| 155 | "no p, no interval" | stale-base | E60-010 | exact |
| 156 | "locked notes and locked tracks are never edited" | stale-base | E60-011 | equivalent |
| 159 | "US1-2 a stale disjoint edit commits -> contrary, defect named" | stale-base | E60-012 | exact |
| 163 | "a refused control -> contrary" | control | E60-013 | exact |
| 167 | "crash excluded, listed, incomplete census" | exclusion | E60-014 | equivalent |
| 170 | "a failed workspace import leaves its cases not observed" | not-observed | E60-015 | exact |
| 173 | "a workspace with fewer than two editable notes leaves its cases not observed, nothing edited" | not-observed | E60-016 | equivalent |
| 181 | "no network or process module imported" | source | E60-017 | equivalent |
| 93 | "bounded dry run: the planted analysis has the line to bound" (twice: SONG_IDS, PER_CLASS) | dry_run | E60-018 | equivalent |
| 101 | "bounded dry run: support (the product refuses both stale cases, commits the control)" | dry_run | E60-019 | exact |
| 106 | "bounded dry run: 1/1 refused with ws.service.stale, control committed" | dry_run | E60-020 | exact |
| 110 | "bounded dry run: the workspace import is an attempt of kind setup" | dry_run | E60-021 | exact |
| 111 | "bounded dry run: cases-result.json and the cases.json copy written" | dry_run | E60-022 | exact |
| 114 | "never of record: mode dry" | dry_run | E60-023 | exact |

Notes on the rows (what differs from the old assertion):

- E60-001 (equivalent): `entry step --step cases` on the registered cases.json gives ok (the C++ make_cases of MG-922) instead of comparing with the oracle's make_cases()
- E60-002 (equivalent): the cases from `entry step --step cases`, SONG_IDS and CLASSES read through `entry describe` instead of module attributes
- E60-004 (equivalent): the replay is the runner: SEED read through `entry describe` (20261203) and every planted import source a file; no configuration other than release exists in the replay
- E60-005 (equivalent): every recorded listing line names program midigenesis_ws and configuration release
- E60-006 (equivalent): every recorded call other than info and snapshot is `edit apply` (listing argv)
- E60-007 (equivalent): every ops text the `entry step --step plan` answers is checked against the planted host's notes as the Sim assert checked it; findings are counted and the check fails instead of raising
- E60-011 (equivalent): no ops text names note 99 (the locked track) or note 10 (the locked note); the old check searched the edit argv text for "99"
- E60-014 (equivalent): the analysis's exclusions list (one row, the case, "crash exit 3221225477") instead of the Sim exclude list; the case id is read from the planted cases file
- E60-016 (equivalent): no edit apply was replayed for workspace main-01 (the replay's edit log) instead of the Sim call list
- E60-017 (equivalent): the import lines of the step list read as text (the analysis moved to C++, MG-947)
- E60-018 (equivalent): SONG_IDS and PER_CLASS are overridable constants (`entry describe`); the planted root bounds them with scripts/experiments/e60/test-overrides.json instead of an edited analysis

Added checks (not old sites): E60-A01 test-mode overrides recorded in the result, E60-A02 registered mode refuses
overrides (exit 7), E60-A03 condition 10 (steps.json without workspaces, exit 5 naming key and file) with the info reply
without result.head keeping the old default (case not observed; E60 reads no required studio key), E60-A04 determinism,
E60-A05 a planted differing case set gives the old not_estimable record and no studio call, E60-A06 a changed kept
snapshot is a kept_file.hash_mismatch technical failure, E60-A07 fixture manifest,
E60-O10-unlisted/-hash/-missing/-no-listing/-other-run/-call-log (on recorded call 1, the info of case main-01#01).
MG-981 T024 additions: E60-A08 SONG_IDS and CLASSES through `entry describe` against the old test's literals (the BOUNDS
line's eight workspaces, the three class names of the refusal-code check); E60-A09 the committed dry-run case set
tests/r6/e60/fixtures/root-dry is make_cases(["main-01"], 1) (`entry step --step cases` with SONG_IDS ["main-01"] and
PER_CLASS 1 as test overrides), the check of the residual row S 93 done as a planted fixture.

Residual baseline sites (docs/lab/round7/residual-python-baseline.md, e60) and the fresh scan of the old file:

site 93: make_cases unneeded: the dry-run case set is the committed planted file tests/r6/e60/fixtures/root-dry (the old make_cases(["main-01"], 1) output)
site 120: make_cases unneeded: `entry step --step cases` on the registered cases.json (E60-001)
site 127: SONG_IDS unneeded: test-mode override file {"SONG_IDS": ["main-01", "main-04"], "PER_CLASS": 2}
site 134: CASES unneeded: the planted root tests/r6/e60/fixtures/root-small holds the small case set (passed as the steps.json root)
site 135: CASES unneeded: as site 134 (the old test wrote the swapped file; nothing is written to the repository)
site 139: CASES unneeded: the restore; the converted test never changes a module attribute
site 163: make_cases unneeded: the crashed case id is read from the planted cases file (first stale_disjoint case)
site 121: CASES unneeded: the registered file is read only through `entry step --step cases`
site 124: SONG_IDS unneeded: read through `entry describe` (E60-002)
site 125: CLASSES unneeded: read through `entry describe` (E60-002)
site 130: make_cases.__defaults__ unneeded: the planted root with SONG_IDS and PER_CLASS overrides (research R12)
