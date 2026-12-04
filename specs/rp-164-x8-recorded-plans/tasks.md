# Tasks: RP-164 (X8) Offline replay of recorded LLM-written MGL plans on the pinned build

**Input**: design documents in `specs/rp-164-x8-recorded-plans/`
**Tests**: no separate test suite; scripts carry self-checks (hashes, row counts, re-encoder self-check, reconciliation).

## Phase 1: Setup

- [X] T001 Verify pinned binary sha256 (d5590d71…f67b7, 69333a75…e83371) of build/windows-msvc/Release and record in out/paper-exp/x8/manifest.json
- [X] T002 Write and commit the analysis plan docs/lab/paper/exp/x8-plan.md (design, limits, measures 1-6, sets, scoring, not_estimable rules) BEFORE any run

## Phase 2: Foundational

- [X] T003 Implement input loading (cells.jsonl of both runs, plan files, tuning.json, recorded report) with sha256 of every input, a full-stderr command runner and the binary-hash stop rule in docs/lab/paper/exp/x8_run.py

## Phase 3: User Story 1 - recorded LLM plans on the pinned build (P1)

**Independent test**: x8-results.json has 183 plan rows' outcomes in m1-m4 and counts reconcile.

- [X] T004 [US1] Implement per-plan validate, compile twice (separate processes), byte and canonical-event identity in docs/lab/paper/exp/x8_run.py
- [X] T005 [US1] Implement decompile + recompile at the cell seed with full decompiler warnings and preserved fraction in docs/lab/paper/exp/x8_run.py
- [X] T006 [US1] Implement the SMF re-encoder (version 1 and 2) with the 100% version-2 self-check, overlap detection and census classification (identical | drift | not_comparable) in docs/lab/paper/exp/x8_analyze.py
- [X] T007 [US1] Aggregate m1-m4 per arm (counts only) in docs/lab/paper/exp/x8_analyze.py

## Phase 4: User Story 2 - plan + engines vs parser-only proxies (P1)

**Independent test**: m5 lists per provider/arm/attribute/seed/set the n, both, b, c, neither counts and McNemar p.

- [X] T008 [US2] Generate proxy cells P-text (`generate --prompt TEXT --seed S`) and P-hint (adds `--tempo HINT`, `--preset HINT` when the hint is a preset) for every (prompt, seed) with an LLM cell in docs/lab/paper/exp/x8_run.py
- [X] T009 [US2] Parse stated attributes from tuning.json (tempo hint; key regex with mode rules minor≡aeolian, major≡ionian, others exact, unstated mode = tonic only; metre only P021 6/8, P028 7/8; genre hint) in docs/lab/paper/exp/x8_analyze.py
- [X] T010 [US2] Score cells with the X2 scorer (first tempo ±1 BPM, declared key, metre), pair within provider/prompt/seed, ITT and PP, seed 2026 primary and seed 7 sensitivity, exact McNemar via stats.mcnemar_exact, and record A0-A3 and A4 and LLM genre as not_estimable in docs/lab/paper/exp/x8_analyze.py

## Phase 5: User Story 3 - construct usage (P2)

- [X] T011 [US3] Count MGL construct usage per provider and arm over plan files in docs/lab/paper/exp/x8_analyze.py

## Phase 6: Polish

- [X] T012 Run x8_run.py then x8_analyze.py; write docs/lab/paper/exp/x8-results.json and docs/lab/paper/exp/x8-results.md (generated from the JSON, with hashes, caveats, nulls; manifest usd 0 and provider_calls 0 as constants because no provider path exists in the scripts)
- [X] T013 Record plan_commit time vs first_command_utc (SC-002); rerun x8_analyze.py and confirm byte-identical x8-results.json; run `git diff --check`; write specs/rp-164-x8-recorded-plans/status.md; commit only own files

## Dependencies

T001 → T002 → T003 → (T004 → T005), T008 → T006, T007, T009 → T010, T011 → T012 → T013. US3 (T011) is independent of US1/US2 after T003.

## Parallel opportunities

T009 and T011 touch analysis code only and can be written while T004/T005/T008 runs execute.

## Implementation strategy

MVP = US1 (m1-m4). Then US2 comparison, then US3 constructs, then polish.

## Phase 7: Convergence

- [X] T014 Assert unique (provider, arm, prompt, seed) keys for recorded LLM cells and record the check in x8-results.json in docs/lab/paper/exp/x8_analyze.py per spec Clarifications Q3 (partial)
- [X] T015 Align field names in specs/rp-164-x8-recorded-plans/contracts/x8-results.schema.md with x8-results.json (stated_attributes, per_arm, nonzero_exit_commands) per contracts/x8-results.schema.md (partial)

## Phase 8: Independent verification fixes (lead request 2026-12-03, verdict "sound with fixes")

- [X] T016 Disclose analysis code written after the run; add "Deviations and post hoc additions" to x8-results.md via docs/lab/paper/exp/x8_analyze.py
- [X] T017 Label post hoc tables and the key-miss list; drop tempo-vs-P-text p values (by construction) and replace the 128 p values with b/c counts plus one exploratory key p per pairing in docs/lab/paper/exp/x8_analyze.py
- [X] T018 State proxy determinism and seed independence and development prompts; footnote construct grammar coincidences; add median preserved fraction; precise parser key statement (18 of 30 read, 7 of 7 bare tonics fail); declared-scale note share; `mgl.compile.unrealized` counts; "What X8 supports" in docs/lab/paper/exp/x8_analyze.py
