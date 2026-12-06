# MG-728 red-team dispositions

Contract commit with the shared scoring rule: `481d4333`. Source: research blind red team, 2026-12-05 (.claude/worktrees/research-paper/out/mg728-redteam/findings.md), 23
findings. Fold-in commit `695fa545` on `feat/mg-728-theory-checkers` unless a row names another. P = the protocol
docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md; R = scripts/experiments/theory_reference/theory_reference.py;
T = scripts/experiments/theory_reference/test_theory_reference.py; S = spec.md; C = contracts/reference-cli.md (this directory). Rows dated before the move (protocol section 11) cite R and T at tests/r6/theory/reference/.

| id | severity | disposition | evidence |
|---|---|---|---|
| B1 | blocker | fixed | S: US2-AS5 and SC-002 (247/247 rule and worked-example passages; key and contradiction correctness reported per class and profile); T: `dev()` key block, which is counted and not gated; T: `selftest()` key examples 12a-12d and `synthetic_cases()` (b)-(d) property tests; C: "Matching and scoring" @ 695fa545 |
| B2 | blocker | fixed | P section 4 records the label exposure before v1 (four labels plus a field survey; no rule outcome seen). P section 6 holds the blind v1 sha256 `5c445ddc...` and the blind per-rule counts. The v1 archive is blind-v1/theory_reference.py.txt. P section 7 has the adjudication rows A1, A2 and F1-F3. S FR-008a and SC-006 @ 695fa545 |
| B3 | blocker | fixed | S FR-008: the pass condition is 0 unadjudicated mismatches. T `KNOWN_LABEL_DEFECTS`: excluded by passage id, count printed, empty at the freeze. P section 8 @ 695fa545 |
| B4 | blocker | fixed | C "Shared exact-multiset scoring rule" (lead decision shared with MG-742 B1 and MG-753 M5; label content deferred to MG-874) and C "Matching and scoring": a rule present in `expected` is scored by `expected` only. T `dev()` comment and rule set. T `KNOWN_FIXTURE_NOTES["hn.cadence_*"]`. P section 8 lists the 12 ids @ 695fa545 |
| B5 | blocker | fixed | S FR-005 (both directions; the MG-728 author writes none of MG-736/742/753); C header "Independence rule"; P header paragraph @ 695fa545 |
| M1 | major | fixed | R `check()`: `no_upper_pair` below three voices (since 7473a31e). S FR-003 and RD15. C "Not applicable". The rule-level not-applicable value is the dict `{rule: reason}` in C "Matching and scoring" and T `dev()`. P row A1 @ 695fa545 |
| M2 | major | fixed | R `bass_pc()` reads the sounding lowest voice, never the chord map's `bass_pc` (since v1). S RD13. T `cross_check_worked_examples()` excludes bass_pc. we-10c is recorded in T `KNOWN_FIXTURE_NOTES` and P section 8 as a fixture defect for the MG-725 follow-up; the frozen MG-725 file is not edited @ 695fa545 |
| M3 | major | fixed | S "Reading decisions" RD1-RD12 (plus RD13-RD15) and FR-012; P section 5 @ 695fa545 |
| M4 | major | fixed | R `pitch_class_vector()` sums integer ticks; flat means `max == min` on integers. S RD14. P row F1 @ 695fa545 |
| M5 | major | fixed | T `unknown_chord_cases()`: V/V before V, bVII at a phrase end, a gap between V and I, minor v -> i, key null with a chord map @ 695fa545 |
| M6 | major | fixed | R `load_passage()` validates every item of the list. R `main()` exits 1 on an internal error. C "Commands" lists every exit-5 condition. T `INPUT_DEFECTS` (17 planted cases) plus an invalid-JSON case @ 695fa545 |
| M7 | major | fixed | T `FORBIDDEN` now also covers scripts/experiments, `import validity`, `import stats`, `sys.path`, eng-support/theory-definitions, mg725-redteam and tests/oracles, and the import uses importlib instead of sys.path. P section 3 holds the opened-file list (self-reported). Checking that list against the tool log is a lead step and is recorded in P section 3 @ 695fa545 |
| M8 | major | fixed | T `cross_check_worked_examples()` compares all 31 typed examples with we-*.notes.json (bass_pc excluded). The check found and fixed the four-beat final chords of 11a and 11c-11g in the typed examples @ 695fa545 |
| M9 | major | fixed | T `synthetic_cases()` covers (a) crossing over E(i, j), (b) D7 order across tonics, (c) the 1e-9 tolerance, (d) Euclidean normalisation, (e) n as the last onset in the span, (f) a rest at tc + 480 and a note held through the window, (g) a note held across V -> V7, (h) the inner-voice exception in minor and never for the bass. R `rank()` was split out so (b) and (c) can be tested. Mutation checks are listed in P section 10 @ 695fa545 |
| M10 | major | fixed | S FR-011 (quoted sentence, C++ not read, frozen v-freeze kept, E51 pre-registered vs secondary); P section 9 @ 695fa545 |
| m1 | minor | fixed | T `tracks_problems()` checks tracks against the role-order indexes in both selftest and dev @ 695fa545 |
| m2 | minor | fixed | R `check()` sorts on `(tick, rule_id, tracks, subtype or "")`; key.estimate sits at tick 0 (since 7473a31e) |
| m3 | minor | fixed | T `near()` uses \|x - stated\| <= 5e-5 for every stated key value @ 695fa545 |
| m4 | minor | fixed | S FR-002: only the `check` command and the rule functions are barred from labels; the dev mode reads them @ 695fa545 |
| m5 | minor | fixed | S FR-002 and C evidence table: the chord map is never an input to `key.estimate` @ 695fa545 |
| m6 | minor | fixed | C evidence table: `as` results carry `profile_status: unverified` @ 695fa545 |
| m7 | minor | fixed | S SC-001/FR-007 and P section 10: the 31 worked-example passages include 3b-alt; `selftest` prints 31 @ 695fa545 |
| m8 | minor | fixed | Same fix as M7: the opened-file list is in P section 3 and the lead checks it against the tool log @ 695fa545 |
| MG-742 M7(b) | major (handed to MG-728) | fixed | C "Reference maintenance rule": reference maintainers do not edit the product checker sources; every reference fix gets a new MG id, a version bump and a change log entry in the protocol; v1 = the frozen set hash @ 3e8d0fcf |
| Lead 2026-12-05 (Python rule) | major (lead) | fixed | Reference moved to scripts/experiments/theory_reference/, allowlist entry removed from tools/repo_check/checks/no_python_tooling.cpp; B5 scan and `python -I` unchanged; P section 11 and Frozen hashes (set f316d0ec...) @ fdc1db51; pins rule dropped (scan covers tests/ only) @ 9a491914; research verification fixes (P sections 3-4 exposure record, move reads, pre-freeze change log in section 11; scan list allows only the own folder; FR-005 and C header bar the new folder; agreement wording rule in P and S SC-002; set a317540b...) @ 02919384 |

Open blockers: 0. Open majors: 0. Deferred to MG-875 (MG-728 red-team follow-up): none of these 23 findings. The two
MG-725 fixture defects that the review surfaced (the we-10c `bass_pc`, and the double listing of the 12 hn.cadence_*
labels) live in MG-725's frozen files. They go to the MG-725 follow-up id and are recorded in spec "Red-team fold-in".
