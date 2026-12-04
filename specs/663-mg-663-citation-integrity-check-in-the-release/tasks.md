---
description: "Task list for MG-663 (R6-086) citation integrity check in the release"
---

# Tasks: Citation integrity check in the release

**Input**: Design documents from `specs/663-mg-663-citation-integrity-check-in-the-release/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: Required (preamble S5, test-first). Named tests: `governance.r6_citations_recount`,
`governance.r6_citations_cache_hashes`, `governance.r6_citations_keys`; each test task is written and run (failing)
before the implementation it guards.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create directories `scripts/r6/paper/` and `tests/r6/paper/citations/fixtures/paper/lit/`
- [X] T002 Create the synthetic paper fixture in `tests/r6/paper/citations/fixtures/paper/`: `lit/C01.json` (reason C01-R1: one fully verified full_text link, the same work listed twice, one `verdict: partial` link with identity/locator/finding all yes, one unreviewed link; reason C01-R2: one `supports` link with access `abstract_only`, one link verified only by a later review round, one contrary entry), `lit/C02.json` (one counted link), `lit/review-C01-C02.json` and `lit/review-round2-C01.json` (override), `sources.json` (summary matching the recount except where a test plants a mismatch; works with cache_file/cache_sha256_all for three cache files, one name-only record, one compared system with a DOI absent from the bibliography, one work in the register only for contrary use), `SOURCES.md` (summary line `counted links: N`), `bibliography.bib`, `manuscript.md` (DOIs ok/exempt/register-gap/missing, arXiv ids, one `[@key]`), `evidence-register.json`
- [X] T003 Register the three ctests in `tests/r6/paper/citations/citations.cmake` (PASS_REGULAR_EXPRESSION `r6_citations_<group>: OK`, TIMEOUT 120, LABELS governance) and include it from `tests/governance/CMakeLists.txt` inside the Python3 guard; re-run `cmake --preset windows-msvc` (configure only)

## Phase 2: Foundational

- [X] T004 Write the shared test harness in `tests/r6/paper/citations/test_citations.py`: group selection (`recount|cache|keys`), in-process runner of the script's `main(argv)` with socket guard (patch `socket.socket.connect`, `socket.create_connection`, `socket.getaddrinfo` to record and raise), sha256 snapshot of a directory before/after, temp output dirs, `--update-golden`, final pass line `r6_citations_<group>: OK`
- [X] T005 Script skeleton in `scripts/r6/paper/citation_integrity.py`: argparse per contracts/cli.md (`--paper-dir`, repeatable `--pdf-dir`, `--rule-file`, `--out-dir`, `--reference-counted` default 366, `--json`), exit codes 0/1/2/3/4 only, rule loading via importlib from the rule file (exit 3 missing, exit 4 without `countable`), JSON input loader (exit 3 missing, exit 4 malformed), report writer (`citation-integrity.json` sorted keys, `citation-integrity.md`), out dir inside paper dir refused (exit 2), summary line, `main(argv)` entry

## Phase 3: User Story 1 - Recount the counted links (P1)

**Goal**: recount per reason and in total with the paper's rule and compare with the `sources.json` summary and `SOURCES.md`.
**Independent test**: `governance.r6_citations_recount`.

- [X] T006 [US1] Tests in `tests/r6/paper/citations/test_citations.py` (group recount), failing first: countable parity table (8 fixed cases); fixture recount: partial not counted (US1-AS1), planted summary mismatch on a temp copy listed as a difference with outcome fail (US1-AS2), duplicate counted once (US1-AS3), unreviewed / abstract_only / later-round override; real paper: exit 0, pass with equal values or fail with each differing field listed, reference 366 and current value shown (US1-AS4); exit codes 2 (bad option, out dir inside paper), 3 (missing sources.json, missing rule file), 4 (malformed JSON, rule file without countable) (US4-AS3); zero socket attempts and paper files unchanged (US4-AS1, US4-AS2)
- [X] T007 [US1] Implement the recount in `scripts/r6/paper/citation_integrity.py`: reviews sorted by `review_order` with later override, per-link verdict classification as `build_sources.load_links`, once-per-reason counting, per-reason counts, compared fields `links_total`, `contrary_entries`, `counted_links`, `verdicts.*`, the `SOURCES.md` counted figure, provenance-gated count vs `evidence-register.json` `verifiedLinks` (informational), orphan reviews, reference block `{brief, current, difference}`
- [X] T008 [US1] Run the recount group until `r6_citations_recount: OK`; commit WIP

## Phase 4: User Story 2 - Verify cached copies by hash (P1)

**Goal**: recompute sha256 of cached copies; `cache absent` is not a failure.
**Independent test**: `governance.r6_citations_cache_hashes`.

- [X] T009 [US2] Tests (group cache), failing first: temp cache with matching bytes -> all `hash-verified`, pass (US2-AS1); one changed byte -> `hash-mismatch` with both hashes, outcome fail (US2-AS2); no cache dir -> `cache absent`, exit 0, other checks still decide (US2-AS3); one file missing -> `file absent`, not a failure (US2-AS4); name-only record listed; `..`/absolute cache_file never opened -> `file absent`; real paper with a non-existent `--pdf-dir` -> `cache absent`; zero socket attempts
- [X] T010 [US2] Implement the cache check in `scripts/r6/paper/citation_integrity.py`: first existing `--pdf-dir` (defaults `docs/lab/pdf`, `docs/pdf`), recorded set `cache_sha256_all` (fallback `[cache_sha256]` when `cache_status` is `hash-verified`), statuses `hash-verified | hash-mismatch | file absent | name-only | not-cached`, path confinement, 1 MiB chunked sha256, counts and full list of non-verified records
- [X] T011 [US2] Run the cache group until `r6_citations_cache_hashes: OK`; commit WIP

## Phase 5: User Story 3 - Resolve every manuscript identifier (P2)

**Goal**: every DOI, arXiv id and citation key resolves, or is listed line by line.
**Independent test**: `governance.r6_citations_keys`.

- [X] T012 [US3] Tests (group keys), failing first: DOI in neither -> `missing` with line number, keys fail, outcome fail (US3-AS1); compared-system DOI absent from bibliography -> `exempt` with reason (US3-AS2); bibliography-only DOI -> `register-gap`, fail (US3-AS3); register-only DOI without exemption -> `bib-gap`, fail (US3-AS4); unknown `[@key]` -> `missing` (US3-AS5); DOI normalisation (URL prefix, upper case, trailing period); empty manuscript -> pass with 0 identifiers (temp copy); golden report equality against `tests/r6/paper/citations/report-golden.json` without `inputs`/`run` (FR-010); real paper lists every unresolved identifier with line numbers and paper unchanged (US3-AS6); static scan: script imports none of `socket`, `urllib`, `http`, `ssl`, `ftplib`, `smtplib`, `subprocess` (FR-007); report contains no secrets (FR-011)
- [X] T013 [US3] Implement identifier extraction and resolution in `scripts/r6/paper/citation_integrity.py`: DOI, arXiv and citation-key patterns, normalisation, bibliography index (doi, eprint, 10.48550 arXiv DOIs, keys), register index (doi, arxiv, work keys), statuses `ok | exempt | bib-gap | register-gap | missing`, one entry per identifier with all lines
- [X] T014 [US3] Generate `tests/r6/paper/citations/report-golden.json` with `--update-golden`, review it by hand against the fixture design, run the keys group until `r6_citations_keys: OK`; commit WIP

## Phase 6: Polish and cross-cutting

- [X] T015 Markdown report wording in `scripts/r6/paper/citation_integrity.py`: one line per difference, per non-verified cache record and per unresolved identifier, for the research lead
- [X] T016 Real-paper evidence run: `python -I scripts/r6/paper/citation_integrity.py --pdf-dir C:/GIT/MidiGenesis/docs/lab/pdf --out-dir docs/lab/engineering/rounds/round6/evidence-release` (cache from the main checkout, read-only) and commit `citation-integrity.json`/`.md`
- [X] T017 Merge main (commit at once), re-run `cmake --preset windows-msvc` (configure only)
- [X] T018 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_citations_recount|governance\.r6_citations_cache_hashes|governance\.r6_citations_keys)"` gives `Total Tests: 3`
- [X] T019 Run the named tests at below-normal priority and `ctest --preset windows-msvc-release -R "^(governance|docs)\."` (binary-dependent failures reported as such) and record the real-paper run's wall time from the test log against the 60 s bound of SC-005; core-release build/tests skipped (B6 and lead override: Python-only feature, gate covers)
- [X] T020 Write evidence under `.autonomy/evidence/MG-663/` (commands, exit codes, log sha256, revision)
- [X] T021 Checklist count 0 for every file in `checklists/`; final report (P9)

## Dependencies

- Setup (T001-T003) -> Foundational (T004-T005) -> US1, US2, US3 (independent of each other; all edit the same two files, so sequential) -> Polish.
- Golden (T014) needs T007, T010 and T013 (the golden covers all three checks).

## Parallel opportunities

- T002 and T003 touch disjoint files ([P]-eligible); the user-story phases share `citation_integrity.py` and `test_citations.py` and run sequentially.

## Implementation strategy

MVP = US1 (recount) with the network and read-only guards; then US2, US3; then evidence and the final test run.
