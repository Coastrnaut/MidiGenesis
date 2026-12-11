# dd-s39: missing and partly done ideas by theme

Slice dd-s39 (10 files at pin f91f77541). Ids R-IDEA-43900..43959. Rows with status missing or partly done only.

## Tool loops and role answers in AI songs

- R-IDEA-43908 (partly done): the tools-withheld final turn exists behind an option but is off for the bench tools arm and the aisong role loops; cells and roles still end with nothing at the limit.
- R-IDEA-43910 (missing): the role output cap is a bare 400-token literal that also cuts tool-call turns; no option reaches it.
- R-IDEA-43911 (partly done): only bench exposes the tool step limit; fullsong waits on MG-1133 and aisong per-role turns have no option or ledger id.
- R-IDEA-43912 (partly done): a role loop-limit fallback is silent in the exit code; MG-1141 covers truncation fallbacks only.
- R-IDEA-43909 (missing): tool results (ok/error, error count) are not recorded, so convergence cannot be audited.
- R-IDEA-43931 (partly done): the album-stage contract (MG-1161) does not yet cover the role cap.
- R-IDEA-43904 (partly done): after a mid-song route failure the song record does not say which parts are model-written, offline or missing, and there is no partial resume.

## Run evidence tooling

- R-IDEA-43902 (partly done): the per-block end check is hand-run awk/find; only index comparison and path-escape checks exist in C++.
- R-IDEA-43906 (partly done): studio lab commands write no binary sha256 or argv.
- R-IDEA-43916 (missing): bench cost per cell makes a failing arm look cheap; no cost per finished plan.
- R-IDEA-43956 (partly done): the cell-coverage check with not-run reasons is docs/lab Python with planted fixtures, not a tested C++ command.
- R-IDEA-43957 (missing): line checkers accept synthetic rows marked real; no model-pin check, no synthetic flag.
- R-IDEA-43958 (missing): exit code 0 does not imply a written .mid outside fullsong.
- R-IDEA-43959 (missing): row classification and no-pooling-across-segments rules are prose only.

## Discovery lab

- R-IDEA-43900 (partly done): no distinct-output count or seed-insensitivity flag in lab reports.
- R-IDEA-43901 (missing): no warning when targets do not separate candidates or when the hypothesis factor is not sampled.

## MGL and product behaviour

- R-IDEA-43939 (missing): MGL has no style or genre declaration, so genre adherence of plans cannot be carried or checked.
- R-IDEA-43915 (missing): src/orchestration/roles/role_tools.cpp:3 still claims a measured MG-375 benefit.
- R-IDEA-43933 (missing): the wrapper that relies on last-value-wins option parsing has no test for MG-1078's strict parser.
- R-IDEA-43928 (missing): no locale and path challenge tests on the development platforms.

## Research design

- R-IDEA-43905 (missing): effort level versus plan refusals is unexamined.
- R-IDEA-43913 (missing): aisong role tool loops staged no proposals; their value is unmeasured.
- R-IDEA-43914, R-IDEA-43951 (partly done): a matched, powered tool-use versus plan-only study on full songs is proposed but not registered.
- R-IDEA-43941 (partly done): local-model acceptance failures dominate; no item targets acceptance as such.
- R-IDEA-43942 (partly done): no repeated model samples per cell in plan studies.
- R-IDEA-43926 (partly done): the Qwen draft plus Claude review cascade has no named ledger home.
- R-IDEA-43952 (partly done): owner-only blind listening rules are agreed; the packet tooling (MG-1140) is pending.
- R-IDEA-43932, R-IDEA-43953 (partly done): manuscript and report wording fixes not yet applied.

## Process and governance

- R-IDEA-43943 (missing): a current-state CLAUDE.md with history in one file.
- R-IDEA-43945 (partly done): log cleanup and other mechanical rules not yet tools; the doc cap is MG-1126.
- R-IDEA-43949 (partly done): the pathspec trap is handled by a brief rule, not a tested helper.
- R-IDEA-43950 (missing): duplicate memory index entries.
- R-IDEA-43955 (missing): no doc-only Spec Kit profile for RP features.
