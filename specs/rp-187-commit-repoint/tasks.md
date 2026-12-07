# Tasks: Re-point research commit citations (RP-187)

**Input**: specs/rp-187-commit-repoint/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Tests**: no new tests; checks are the helper re-scan, validate_round6.py, rp167_check.py and sha256 comparisons.
Every task commits its own paths and pushes to origin research/paper.

## Phase 1: Setup

- [X] T001 Extend the throwaway helper out/rp187/scan.py (gitignored, `python -I`) with an `apply` mode that replaces each citation by "the mapped new id truncated to the cited token's length", skips the exempt list (FR-005, RP-185 scripts, docs/lab/paper/ledger.json, docs/lab/round6/tools/**) and preserves bytes (CRLF/LF, BOM)
- [X] T002 Record the pre-change baseline in out/rp187/: sha256 of the five frozen files, validate_round6.py output, rp167_check.py output

## Phase 2: Foundational

- [X] T003 Confirm by repeat search (raw sha256, LF sha256, blob id) that no research manifest records a current hash of a file in the apply set (research.md table); list any new hit for re-hashing in T012

## Phase 3: User Story 1 - readers resolve cited commits (P1)

**Independent test**: re-scan reports 0 places outside the exempt list; a sample of replaced tokens resolves to commits.

- [X] T004 [US1] Apply to docs/lab/paper/** except manuscript.md, ledger.json, preregistration.json and exp/x8-plan.md; check that `_pin.commit` in docs/lab/paper/archive/reread-audit/manifest.json equals the pin in every audit record (reread pin equality, SC-001); commit
- [X] T005 [US1] Apply to docs/lab/eng-support/** except the RP-185 script rp169_probe.py; run `python -I docs/lab/eng-support/tools/rp167_check.py` (0 errors); commit
- [X] T006 [US1] Apply to the remaining docs/lab/** (round6 non-generated files: inventory.md, paper-code-mismatches.md, experiments-path-map.md, ledger.json; process/, cookbook/ and other folders except RP-185 scripts); commit
- [X] T007 [US1] Apply to specs/rp-*/** (except specs/rp-187-commit-repoint); commit

## Phase 4: User Story 2 - frozen text stays verifiable (P1)

- [X] T008 [US2] Add the dated 2026-12-05 note to docs/lab/paper/v2/README.md (paper-side frozen files: preregistration.json, exp/x8-plan.md, v2/decision-rules.md; ids are pre-rewrite ids, resolvable through engineering's map; content identical outside .autonomy evidence, checkpoints and logs)
- [X] T009 [US2] Add the dated note to docs/lab/round6/experiments-path-map.md (experiments-r6.md and ledger-proposal.json, and prompts.md text copied from the proposal); commit T008-T009
- [X] T010 [US2] Compare the five frozen files with the T002 sha256 values (all equal)

## Phase 5: User Story 3 - generated and manifest files consistent (P2)

- [X] T011 [US3] Re-point generator sources under docs/lab/round6/tools/ (blocks/*.py, build_proposal.py, r6_features.py, r6_themes.py, validate_round6.py) only where the rendered text is absent from ledger-proposal.json and experiments-r6.md; run `python -I docs/lab/round6/tools/build_proposal.py` twice (byte-identical, pinned outputs unchanged, else revert that edit); run validate_round6.py (0 errors, 42 experiments); commit sources and regenerated prompts.md / round6-plan.md
- [X] T012 [US3] Re-hash any manifest entry found by T003 (none expected) with a dated note

## Phase 6: User Story 4 - paper pin (P2)

- [X] T013 [US4] Apply to docs/lab/paper/manuscript.md (pin 8 and 40 characters, Table A1) and add one dated sentence to "Reproducibility statement and artifact availability"; commit

## Phase 7: Polish

- [X] T014 Re-scan; write specs/rp-187-commit-repoint/status.md (counts only, data-model.md contract); check SC-003 (no line with an old id next to its new id in the feature diff) and SC-005 (every changed hex token in the diff keeps its length); commit
- [X] T015 List ids left in RP-185 scripts and docs/lab/paper/ledger.json for the lead; draft the engineering message (map no longer needed after merge; citation-integrity.json snapshot is pre-RP-187)

## Dependencies

T001-T003 first; US1 (T004-T007) before US2 check T010; T011 independent of US1; T013 after T001; T014-T015 last.
Parallel: none (one helper, sequential commits in one worktree).

## Implementation strategy

MVP = US1 (all non-generated text). Then notes, generator, manuscript, status.

## Analyze (2026-12-05)

Coverage FR 13/13, SC 6/6, 0 critical. Fixed: A1 SC-005 length check added to T014; A2 audit pin equality added to T004.

## Phase 8: Convergence

- [X] T016 Resolve a random sample of re-pointed tokens with `git cat-file -t` (each must name a commit reachable from HEAD or origin/main) and record the result in specs/rp-187-commit-repoint/status.md per US1 independent test (partial)
