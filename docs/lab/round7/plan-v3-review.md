# Research review of Round 7 plan v3 (research lead, 2026-12-07)

Reviewed: `docs/lab/engineering/rounds/round7/round7-plan.md` at 5e5a45089 (branch docs/round7-plan-ledger), against `docs/lab/paper/v2/equivalence-checklist.md` and `docs/lab/round7/residual-python-baseline.md`. Each item is a proposal with an acceptance check. Research does not edit the plan.

## 1. Residual list (section 8.5)

Covered. The scan finds 197 set or call sites (more than the baseline's 159, extra sites through the `MOD`, `mod2` and `self.mod` aliases, tuple assignments) plus 252 attribute reads. Every baseline site is listed under its feature. One wording fix: 8.5 says a site may be unneeded where "the fake-studio fixture now supplies" it. There is no fake studio any more, so this should read "the input fixture".

## 2. Blockers before the plan merges

**B1. Registered constants and test overrides.** Most residual names are registered constants that the tests shrink or replace: `SEEDS`, `SONGS`, `RESAMPLES`, `LEVELS`, `MDE`, `MARGIN`, `THRESHOLD`, `BOOT_SEED` and others. Once the analysis is C++, a test can only shrink them through a parameter of the command. If that parameter works in a registered run, a registered constant can be changed without any edit to the frozen text, which is a silent deviation. Proposed acceptance for every migration:
- a constants census per entry, listing each registered constant with its old Python value and its new value, identical, in the equivalence report;
- one source for each constant, which the residual Python test reads (for example a `--describe` output of the entry's command), instead of a copy;
- overrides only in a test mode that writes `overrides` into the result and manifest. The runner refuses that mode in registered mode, and `mg_evidence result check` rejects a result with overrides as a registered result. One planted case for each.

**B2. Old entry tests between migration and HD/HE.** Each migration (for example MG-930 for E02) rewrites `analysis.py` into a thin step list. The old `tests/r6/eNN/test_eNN.py` loads that file in-process and calls functions that no longer exist there (E02: `flat`, `segment`, `form_score` and others). So the old test breaks at the migration, days before HD/HE convert it, and the migration acceptance does not say what happens to it. Under gate pressure a migration agent would edit T3 assertions to make it pass. Proposed rule for every migration feature:
- the old test is pointed at the pre-migration copy of the analysis (the `--old-rev` export of `mg_evidence equiv`, MG-907). The diff of the test file shows only the load path changed and no assertion edits. It stays the oracle for the later mutation run;
- in the same feature, each pinned behaviour of the entry's checklist row and each T3 assertion that concerns the new code gets its own test against the new code. So the shipped script is never untested in the window;
- any other edit to an old entry test before HD/HE returns the feature.

## 3. Schedule checks

**Certificate B (2 h in parallel with A, section 8.6).** Feasible only if research's merge checks run continuously during Round 7: path-map rows, equivalence reports, the residual list per conversion, and pinned behaviours as each group lands. The candidate SHA must also differ from the last checked main only by recorded merges. At the candidate SHA, research then runs:
- `freeze --check`;
- the code-dependent section B rows (E17, E03, E43, E44, E39/C13, E59, the E31 premise, the E29 seed-sensitivity census, which is a run on dev songs);
- the registered-run no-peek check, including the recorded-input check of 5.5.
Proposed: plan 4 h for certificate B, so 2 h of buffer for the E29 census and any re-check. That moves the freeze to about Thu Dec 10 00:00 EST unless certificate A also runs long. If any build-input change lands after research's last group check, the affected rows are re-checked and the clock restarts.

**About 8 h from the runs of record to Paper v2 evidence.** Realistic only for the mechanical part:
- the tables, `numbers.md` and the claim table from `mg_evidence`;
- the placeholder branches of sections 5-7 filled;
- the limitations rows L3 and L6-L17;
- deviation-log rows for technical failures;
- E39 after its sources.
It does not cover:
- a blind red-team pass on the filled results (the paper's practice for every claim);
- RP-031, which runs after the record under C15's caps, with the protocol freeze, the mock dry run and the paid run itself;
- Track B on Linux;
- any rerun forced by a technical failure in the 16 h window, an assumption the Round 6 plan does not give hours for.
Proposed: rename the milestone "Paper v2 evidence pack (mechanical fill)" Thu Dec 10 22:00 EST, and add separate lines for the results red-team (about 1 day), RP-031 (about half a day after C15) and Track B.

## 4. No change needed

- Section 3 (a)-(h) restates the checklist faithfully, including O10, 5.3 and 5.5, I1-I3, draw order, pinned paths and the realise variants.
- Freeze steps (section 10) match readiness section B: Track B only after the Windows record exists, and RP-031 after the record under C15.
- Risks R4, R12 and R13 name the right checks.
