# Tasks: Python studio client and experiment scaffold (MG-752)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/op-verbs.md. Implement starts only when MG-740 is on
main (`git log main --oneline --grep MG-740` shows its merge with implement done); tests are cmake -P drivers.

## Phase 1: Setup

- [X] T001 Merge main (MG-740 replay) and re-read scripts/experiments/studio.py `op replay` and the MG-740 contracts in specs/740-*/contracts/

## Phase 2: Foundational

- [X] T002 Add the client section (Client, StudioError, Result dataclass; calls through `run_child` and the `studio` template; FR-005 provider arguments only `offline`/`mock`/`mock:`/`replay:`, any other refused before a child starts; FR-013 no retry) to scripts/experiments/studio.py
- [X] T003 Add `client-api write|check` and the generated block markers `# BEGIN generated studio api` / `# END generated studio api` (sorted command ids) to scripts/experiments/studio.py

## Phase 3: User Story 1 - typed client calls (P1)

- [X] T004 [US1] Request validation against the live catalog entry's closed schema; `rejected` transcript record with `op.usage.unknown_request` / `op.validation.params` (StudioError names the field), no child (scripts/experiments/studio.py)
- [X] T005 [US1] Client call record fields command_id, args_sha256, exit, envelope_sha256, revision_content_hash in the transcript child record (scripts/experiments/studio.py)
- [X] T006 [P] [US1] tests/r6/operator/client/client.cmake (registration) with client_catalog/client_schema/client_smoke.cmake: governance.r6_studio_client_catalog (block equals fresh generation, one wrapper per command), governance.r6_studio_client_schema (planted unknown command, invalid field and a non-mock provider, no child), cli.r6_studio_client_smoke (mock: session on a scratch R6-004 song); skip line plus OK line without midigenesis_ws; include from tests/CMakeLists.txt

## Phase 4: User Story 2 - scaffold, freeze, run (P1)

- [X] T007 [US2] `op new-experiment <name> [--root]`: name `[a-z0-9-]+`, new; prereg.md with the 23 `- **Field**: value` lines of docs/lab/round6/experiments-r6.md, run.py template inserting scripts/experiments into sys.path, fixtures.json `{"fixtures": [{"path", "sha256"}]}`, results/ (scripts/experiments/studio.py)
- [X] T008 [US2] `op freeze <name>`: refusals `op.freeze.field_missing`, `op.freeze.cost_not_offline`, `op.freeze.fixture_hash` (exit 7); AST lint rules unseeded-random, wall-clock, unlisted-read, subprocess-or-socket, hash-order over run.py and same-folder imports; prereg.lock.json `mg.r6.experiment.lock/1` (scripts/experiments/studio.py)
- [X] T009 [US2] `--entry docs/lab/experiments/<name>/prereg.md` in scripts/experiments/run_experiment.py: recompute the three sha256, refuse `freeze_mismatch`
- [X] T010 [P] [US2] tests/r6/operator/scaffold/{experiment_scaffold,experiment_freeze,experiment_lint}.cmake: governance.r6_experiment_scaffold, governance.r6_experiment_freeze (3 planted integrity defects, 3 post-freeze edits), governance.r6_experiment_script_lint (5 planted hazards as `.py.txt` files under tests/r6/operator/scaffold/planted/, so no Python file sits outside scripts/experiments)
- [X] T011 [US2] tests/r6/operator/driver/driver.cmake: scripted session (scaffold, edit, freeze, plan, run on mock:) in a scratch root

## Phase 5: User Story 3 - authored replay (P2)

- [X] T012 [US3] tests/r6/operator/driver/authored_replay.cmake: cli.r6_operator_authored_replay (templates x cookbook families x 24 R6-004 songs, dedup by content hash; planted hazard scripts incl. post-processing after the last call; `op replay` on a fresh scratch copy; re-execution identity; unrecorded-call count from the wrapper child log)

## Phase 6: User Story 4 - client/CLI parity (P2)

- [X] T013 [US4] cli.r6_studio_client_cli_parity in tests/r6/operator/client/client_parity.cmake: every catalog example and the refusal cases (locked unit, stale base, consent absent, budget exhausted, schema-invalid) both ways; envelopes, revision hashes, error classes identical

## Phase 7: Polish

- [X] T014 [P] .claude/skills/r6-new-experiment/SKILL.md and docs/lab/engineering/rounds/round6/operator/studio-client.md
- [X] T015 [P] honesty-reasons.json entries for new PASS_REGULAR_EXPRESSION drivers; scripts/experiments/README.md row; pins-manifest class for new planted fixtures (cmake -DCLASS=pins -P cmake/goldens_update.cmake; implement: the planted files and drivers hold no 64-hex literal, so nothing is pinned)
- [ ] T016 Run the SC-006 anchored ctest line and fix failures

## Dependencies

T001 -> T002/T003 -> US1 (T004-T006) -> US2 (T007-T011) -> US3 (T012, needs MG-740 replay) ; US4 (T013) after US1. T014/T015 any time after T008.

## Strategy

MVP: US1 (client + catalog/schema/smoke tests). Then US2, then the two acceptance tests.

## Phase 8: Convergence

- [X] T017 Record in specs/752-*/spec.md (Clarifications, Edge Cases, SC-005) that a catalog example whose two direct CLI runs already differ (studio export --format archive) is classified product_nondeterministic, listed by name and excluded from the identity count, per SC-005 (partial)
