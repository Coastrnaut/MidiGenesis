# Research: MG-3836

## R1. Who takes the shared default today

| Caller | Version it sends | Source | Decision |
|---|---|---|---|
| Arms, both first requests and the baseline | 1 (the short request signature fixes it) | `src/orchestration/plan_rule_arms.cpp`, `llm_song_plan.cpp` | name version 1 |
| Arms, repair turn | the shared default (2) | `plan_rule_arms.cpp` | name version 2 |
| Factory batch | none | `src/ai/factory/factory_spec.cpp` `cellRequestText` | no change, held by the test |
| Harness stage `S0` and its repair turn | 2, named already | `tests/tools/real_validation.cpp` | no change |
| Studio song route, window planner, long plan | the shared default, or `--plan-prompt` | `studio_song.cpp`, `llm_song_plan.h`, `long_plan.cpp` | keep: a new default is meant for them |

**Decision**: keep every byte. The ledger's "version 2" holds for the repair turn; the first requests keep the text they have.
**Rationale**: AC-1 asks for the exact bytes from before.
**Alternatives considered**: moving the first requests to version 2 would change the arms; refused.

## R2. Moving the default in a test

**Decision**: the default value of the options comes from one function; a scoped switch, used by tests only, replaces it.
**Alternatives considered**: a second build with another constant (two definitions of one type in a program; not allowed), a source scan
for the default (does not prove bytes).

## R3. X3 and X4: which cells use the plan prompt (read 2026-12-21, plans only, nothing sent)

Read: `f-programme/X3-plan*/` and `X4-plan*/` in the engineering scratch folder (`x3-plan.json`, `x3-cells.tsv`, `x4-plan.json`,
`x4-cells.tsv`, `work/arm-*.json`, `README-REPIN.md`), and `src/ai/factory/`. No sealed material was opened.

| Run | Arm | Cells | Request comes from | Uses the plan prompt |
|---|---|---|---|---|
| X3 | `legacy-exact-funk` | 24 songs: 009 017 018 022 023 032 038 043 054 060 064 065 072 116 119 133 135 138 148 162 169 173 178 179 | sheet `funk-harness-used-001-200@1`, pinned by hash 1fc9a202… | no |
| X3 | `legacy-exact-industrial` | 12 songs: 024 037 038 050 065 067 070 080 089 104 128 196 | sheet `industrial-harness-1212@1`, 26887c68… | no |
| X4 | `sheet-chart2` | cells 1 to 20 | sheet file `x4-chart2.json`, 4d10a833… | no |
| X4 | `sheet-chart3` | cells 1 to 20 | sheet file `x4-chart3.json`, f8494133… | no |

**Finding 1**: 0 of the 36 X3 rows and 0 of the 40 X4 rows use the plan prompt. Each arm file names a sheet and its hash; the cell's
request and system text are assembled from that sheet, and both hashes are in the cell table. The factory code never asks for a plan
prompt.

**Finding 2**: a default on main cannot reach the pinned builds. The X3 plan pins program files by path and hash
(`build-proto-509066242b`, `midigenesis_ws.exe` 6e12107b…, re-pinned from `f720663c14`); the X4 plan pins the build P18 (`6749c5f0e`,
`midigenesis_ws.exe` 85c289fe…). The default is compiled into the program, no setting or file carries it, and a drop folder is
read-only, so a change on main exists only in later builds.

**What would reach them**: re-pinning a run to a later build. Even then finding 1 holds: the sheet decides the text, and a send whose
bytes differ from the approved cell is refused.

## R4. Other runs that follow the default

Three offline experiment sources call `studio song create`: E65 (no provider, so no plan request), E42 and the validity set (a scripted
mock provider for some calls; the request is built with the shared default and answered by the script, nothing leaves the machine).
Their runs of record use a pinned build. **Decision**: leave them as they are, because the frozen experiment files are not edited; a
later run on a newer build, or a paid run over this route, should pass `--plan-prompt 2`.
