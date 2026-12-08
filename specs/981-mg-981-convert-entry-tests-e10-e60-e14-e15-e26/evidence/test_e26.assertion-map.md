old: tests/r6/e26/test_e26.py assertions: 22 new: tests/r6/e26/test_e26.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence)

Subject: `mg_evidence entry describe|analyze --entry E26` (subprocess), fed planted run folders whose arm and control
bundles are made by `mg_evidence` from tests/r6/e26/fixtures/, and the runner dry run of the repository's runner on a
planted root. Counting rule (FR-003): every `c.expect(` and `assert` site. Every old site maps in order (E26-001..021); old line 73 (the control_check call, MG-981 T034) shares E26-001 with
the assertion on line 74.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 73 | `control = mod.control_check(a["A"]["run"], base / "control")` (MG-981 T034: a residual call the MG-966 `check(` rule counts as a site, evidence/map-coverage.md; baseline site 71; now the analysis's own control check, read from the result) | analysis | E26-001 | equivalent |
| 74 | "US2/AC1 the planted token is the only difference of the control pair" | analysis | E26-001 | exact |
| 76 | "US2/AC3 no control file in an arm bundle" | analysis | E26-002 | exact |
| 79 | "US1/AC1 three identical arms -> support, rate 1.0, one content root" | analysis | E26-003 | exact |
| 83 | "US1/AC3 environment differences listed by field, outcome unchanged (SC-003)" | analysis | E26-004 | exact |
| 85 | "wall time per stage" | analysis | E26-005 | exact |
| 86 | "census.json: both pairs with every content file counted" | analysis | E26-006 | exact |
| 88 | "FR-010 no p-value, no family, moves nothing" | analysis | E26-007 | exact |
| 94 | "US1/AC2 one changed content file -> contrary naming it with entry, stage, offset (SC-001)" | analysis | E26-008 | exact |
| 104 | "FR-004 the writer is named from the lineage records when present" | analysis | E26-009 | exact |
| 109 | "a file in A_repeat only -> contrary (same-build repeat counts)" | analysis | E26-010 | exact |
| 113 | "US3/AC2 differing not_run lists listed and contrary: ).get('not_run_counts')}" | analysis | E26-011 | exact |
| 119 | "US2/AC2 an impure control -> not_estimable naming the extra file" | analysis | E26-012 | exact |
| 122 | "US2/AC2 a missed control -> not_estimable" | analysis | E26-013 | exact |
| 127 | "a control file in an arm bundle is refused" | analysis | E26-014 | exact |
| 134 | "US3/AC1 a failed arm -> not_estimable naming arm, step and exit code" | analysis | E26-015 | exact |
| 140 | "FR-009 a clean-room arm that changed the main checkout -> not_estimable" | analysis | E26-016 | exact |
| 149 | "a damaged bundle never gives support" | analysis | E26-017 | exact |
| 157 | "FR-009 no network module imported (new: the step list's import lines as text)" | analysis | E26-018 | equivalent |
| 163 | "runner dry run: arms not run" | analysis | E26-019 | exact |
| 167 | "deviations D1-D4 written to deviations.md" | analysis | E26-020 | exact |
| 168 | "no studio call in the dry run" | analysis | E26-021 | exact |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e26)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 71: control_check unneeded: the control pair is two planted copies of arm A's run folder with their own tokens; the analysis's own control check is read from the result (E26-001)
site 74: release_problems unneeded: planted arm bundles; the analysis's census (census.json) shows no control file in them (E26-002)
site 75: judge unneeded: `entry analyze --entry E26 --mode dry` on planted arms judges them (E26-003)
site 90: judge unneeded: as site 75 on the changed-file case (E26-008)
site 100: judge unneeded: as site 75 with lineage records planted (E26-009)
site 106: judge unneeded: as site 75 on the A_repeat case (E26-010)
site 110: judge unneeded: as site 75 on the not_run case (E26-011)
site 116: judge unneeded: as site 75 on the impure control (E26-012)
site 119: judge unneeded: as site 75 on the missed control (E26-013)
site 122: plant_control unneeded: the control token is planted by the test into the arm folder (E26-014)
site 124: judge unneeded: as site 75 (E26-014)
site 131: judge unneeded: as site 75 on the failed arm (E26-015)
site 137: judge unneeded: as site 75 on the clean-room case (E26-016)
site 143: judge unneeded: as site 75 on the damaged bundle (E26-017)
