# Tasks: Read-only ledger views (MG and RP)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/ledgers.md](contracts/ledgers.md), [quickstart.md](quickstart.md)

**Parked**: no task starts before rc.2 and the owner's unpark; MG-1171 and MG-1173 come first. Tests are the planted
fixtures run by the docs job, never CTest. No task writes either ledger.

## Phase 1: Setup

- [ ] T001 Add the empty snapshot folder with a short README (what a snapshot is, how to name one) in manual/ledgers/snapshots/README.md
- [ ] T002 Add `.autonomy/ledger.json` and `docs/lab/paper/ledger.json` (read-only, at the built commit) and `manual/ledgers/snapshots/` to the input allowlist in manual/_env/inputs.txt

## Phase 2: Foundational

- [ ] T003 Add the `ledgers` step (options `--commit`, `--snapshot`; exit codes 0/1/2 per contracts/ledgers.md) reading each ledger with `git show <commit>:<path>` and recording "digest before" and "digest after" in manual/_env/docs.py
- [ ] T004 Make the step fail with finding `digest-changed` when "digest before equals digest after" does not hold, in manual/_env/docs.py

## Phase 3: User Story 1 - status as it is, with provenance (P1)

**Independent test**: quickstart step 1 and step 5.

- [ ] T005 [P] [US1] Add the positive fixture (both ledgers current, one requirement covered) in manual/_env/fixtures/ledgers/positive/
- [ ] T006 [US1] Write the MG view and the RP view as two separate pages, each with path, read commit, last-change commit and digest, and every item's id, name and state copied as-is (unknown state words shown with a notice), in manual/_env/docs.py

## Phase 4: User Story 2 - an old ledger says so (P1)

**Independent test**: quickstart steps 2 and 3.

- [ ] T007 [P] [US2] Add the stale snapshot fixture (MG ledger copy named with an older commit) in manual/_env/fixtures/ledgers/stale-snapshot/
- [ ] T008 [P] [US2] Add the unreadable ledger fixture in manual/_env/fixtures/ledgers/unreadable/
- [ ] T009 [US2] Set freshness current, stale (with both commits) or unavailable (with the reason, reported as a finding) in manual/_env/docs.py

## Phase 5: User Story 3 - coverage per requirement (P2)

**Independent test**: quickstart step 4.

- [ ] T010 [P] [US3] Add the coverage fixtures (missing, unverified, stale) and the unknown-item fixture in manual/_env/fixtures/ledgers/{coverage-missing,coverage-unverified,coverage-stale,unknown-item}/
- [ ] T011 [US3] Compute the verdict per requirement with precedence covered > stale > unverified > missing from MG-1171 `verifies`/`satisfies` links and MG-1174 statuses (tests count as missing when MG-1174 is absent); write it only under build/manual/, in manual/_env/docs.py
- [ ] T012 [US3] Report `unknown-ledger-item` findings naming the record and the id, in manual/_env/docs.py

## Phase 6: Polish

- [ ] T013 Run the `ledgers` step on all 7 fixtures in the docs job, check the 20-second budget for both real ledgers, and count that every MG and RP id appears exactly once in its own view (SC-003), in .github/workflows/docs-ci.yml
- [ ] T014 Run quickstart.md end to end and record ledger digests before and after (SC-002) in the implementation commit message and the feature's evidence log (never by editing this spec folder after its gate)

## Dependencies

Setup → Foundational → US1 → US2 → US3 → Polish. US2 and US3 fixtures ([P]) can be written beside US1.

## Implementation strategy

MVP is US1 plus US2 (the drafted acceptance: stale shown stale, nothing written). US3 follows.
