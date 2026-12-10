# Tasks: Native offline `mg_evidence sources check` (MG-1017, F36)

**Input**: Design documents from `specs/1017-mg-1017-native-offline-mg-evidence-sources/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/sources-check.md, quickstart.md

**Gate**: no task below starts until the lead reports MG-1013 done and its branch is merged into this one (plan.md
implementation gate). Tests are the acceptance evidence (spec names them per AC).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Merge the MG-1013 branch into `round8/mg-1015-1017-crosswalk` when the lead reports it done; read its research-tools option name and the CMake block that guards research-only sources in `tools/evidence/CMakeLists.txt`
- [ ] T002 Write `tools/evidence/sources/rule-v1.json` (schema `mg.r8.sources_rule/1`, version 1, the fields of data-model.md: countable prefixes "ok"/"yes"/"yes", verdict "supports", link_access "full_text", norm_key "trim-lower", review_order "round-numeric", verdict_map reject->rejected, partial->partial, weak->partial, supports->not_counted, provenance_revision_gate 3)
- [ ] T003 In `tools/evidence/CMakeLists.txt`, inside the MG-1013 research-tools guard, add `sources.cpp` to mg_evidence_lib and generate a header embedding rule-v1.json (file(READ) + configure_file into the binary dir; CRLF normalized to LF); register `sourcesCommands()` in `tools/evidence/commands.cpp` under the same compile definition

## Phase 2: Foundational

- [ ] T004 Create `tools/evidence/sources.h` / `tools/evidence/sources.cpp`: the `sources check` command (options `--paper-dir`, `--pdf-dir` repeatable, `--rule`, `--out-dir`, `--public`, `--json`), input reader with exit 3 (`sources.io.*`) for a missing required input (bibliography.bib, sources.json, SOURCES.md, manuscript.md) and exit 4 (`sources.parse.*`) for malformed JSON, non-UTF-8 or a bad rule file, exit 2 (`sources.usage.out_dir_inside`) for an output folder inside the paper folder, paths shown relative to the paper folder, sorted deterministic result `mg.r8.sources_check/1`

## Phase 3: User Story 1 - references resolve or are named (P1, AC01)

- [ ] T005 [US1] Implement keys in `tools/evidence/sources.cpp`: DOI/arXiv/[@key]/\cite extraction per manuscript line (citations.py DOI_RE, ARXIV_RE, GROUP_RE, KEY_RE, CITE_RE), norm_doi, norm_arxiv, parse_bib, arXiv-DOI cross-resolution, statuses ok, missing, bib-gap, register-gap, exempt (compared system, contrary/partial use)
- [ ] T006 [P] [US1] Write planted roots `tests/evidence/sources/fixtures/keys/` (one missing key, one bib-gap DOI, one exempt compared system, one arXiv DOI vs bare id, tricky ids with trailing punctuation and versions) and `tests/evidence/sources/sources_check_test.cmake` case `keys` with hand-written expected identifier rows
- [ ] T007 [US1] Write the `evidence.r8_sources_no_network` check (`tests/evidence/sources/no_network.cmake`): reads the link closure of mg_evidence (`$<TARGET_LINKER_FILE...>` list written at configure time by `file(GENERATE)` from `LINK_LIBRARIES`) and fails on a Qt Network, ws2_32, winhttp, wininet, curl or ssl library

## Phase 4: User Story 2 - recount from data, failures included (P1, AC02)

- [ ] T008 [US2] Implement recount in `tools/evidence/sources.cpp` with the rule data: reviews in numeric round order, countable + full_text, per-reason unique work keys, verdicts, links_total, contrary_entries, counted_links, provenance gate (revision < 3 or source URL and cache hash), differences against sources.json summary and the SOURCES.md `counted links: N` line, orphan reviews, evidence-register verifiedLinks match
- [ ] T009 [P] [US2] Write the hand dataset `tests/evidence/sources/fixtures/recount/` (2 claims, 3 reasons, 9 links: counted, partial, rejected, unreviewed, duplicate work key, no full-text access, one contrary; review-round2 and review-round10 on the same link) and its hand-written golden `tests/evidence/sources/fixtures/recount-golden.json`; test case `recount` (golden equality, two runs byte-identical, one planted summary difference reported)
- [ ] T010 [US2] Implement the cache check in `tools/evidence/sources.cpp` (cache folder = first existing --pdf-dir; statuses not-cached, unchecked, name-only, file absent, hash-verified, hash-mismatch; path escaping the folder is `file absent`; no cache folder gives `absent`)

## Phase 5: User Story 3 - claims map (P2, AC03)

- [ ] T011 [US3] Implement the claims map in `tools/evidence/sources.cpp` (per claim, reason and work key: ok, missing-source, provenance-ungated; limitation text or `no-limitation-stated`) and `outcome`
- [ ] T012 [P] [US3] Write `tests/evidence/sources/fixtures/claims/` and test case `claims` (missing source named, provenance-ungated link, limitation kept, absent limitation listed)

## Phase 6: User Story 4 - public summary (P2, AC05)

- [ ] T013 [US4] Implement `--public` redaction in `tools/evidence/sources.cpp` on every string of the result and the md view (Clarifications patterns; sha256 exemption only for 64 lowercase hex in a field whose name contains `sha256`), counted in `privacy.redactions`
- [ ] T014 [P] [US4] Write `tests/evidence/sources/fixtures/privacy/` (an absolute path, a MidiGenesis-out locator, an `sk-` key; plus a real sha256 that must stay) and test case `privacy` (3 redactions, none of the 3 strings in any output byte, sha256 kept; default view relative paths)

## Phase 7: User Story 5 - equivalence with citations.py (P2, AC06)

- [ ] T015 [US5] Write `tests/evidence/sources/equivalence_test.cmake`: copy tests/r6/paper/citations/fixtures/paper to a scratch folder and plant 4 variants (missing key, duplicate link, changed cached byte, no cache folder); for each of the 5 roots run `python -I scripts/experiments/citations.py --paper-dir R --rule-file docs/lab/paper/tools/integrate.py --out-dir <scratch> --json` (integrate.py read-only, sha256 before and after equal) and `mg_evidence sources check --paper-dir R --json`; compare keys (kind, id, status), recount (difference fields, per_reason), cache (work_key, status) and exit codes; a planted `--rule` with version 2 gives `method-mismatch` naming the version; the historical golden `tests/r6/paper/citations/report-golden.json` is only read

## Phase 8: User Story 6 - caller dispositions (P3, AC04)

- [ ] T016 [US6] Write `tests/evidence/sources/dispositions.tsv` (header `script purpose callers disposition owner notes`; disposition one of port, retire, research-decides) from a fresh repository search (prune out/r6-holdout) for citations.py and the docs/lab/paper/tools scripts, and `tests/evidence/sources/dispositions_check.cmake` (each `file:line` caller exists and names the script within 3 lines; a planted wrong caller fails naming the row)

## Phase 9: Registration and verification

- [ ] T017 Write `tests/evidence/sources/CMakeLists.txt` registering the 7 tests (`evidence.r8_sources_keys`, `_recount`, `_claims`, `_privacy`, `_equivalence` (only with Python3), `_dispositions`, `_no_network`), LABELS evidence, TIMEOUT 300; include it from `tests/evidence/CMakeLists.txt` inside the research-tools guard
- [ ] T018 Build through the build token and run `ctest --preset agent-ninja-release -R "^evidence\.r8_sources_" -j 4 --timeout 900` plus `^(governance|docs)\.` through the test token; save logs as `specs/1017-mg-1017-native-offline-mg-evidence-sources/evidence/*.txt`
- [ ] T019 Scope check: `git diff --stat <base> -- scripts/experiments tests/r6/paper docs/lab/paper tools/evidence/release.cpp .autonomy/ledger.json` empty, saved as `evidence/scope.txt`

## Dependencies & Execution Order

- T001 (MG-1013 merged) blocks everything. T002-T004 before stories. US1 and US2 (P1) first; T005 before T015;
  T008 and T010 before T015. US3, US4 depend on T004 only. US6 is independent of the code (data + check).
- Fixture tasks marked [P] can be written in parallel with their story's code.

## Parallel Example

```text
T006 keys fixtures || T009 recount fixtures || T012 claims fixtures || T014 privacy fixtures || T016 dispositions
```

## Implementation Strategy

MVP after the gate: T001-T009 (keys and recount with the no-network proof). Then cache, claims, privacy,
equivalence, dispositions; commit after each phase.
