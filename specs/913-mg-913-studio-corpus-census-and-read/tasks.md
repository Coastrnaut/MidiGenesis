# Tasks: `studio corpus census/read/taxonomy/holdout-verify` and the attribute sidecars (MG-913)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/corpus-cli.md, quickstart.md
**Tests**: required by the ledger acceptance (core.r7_corpus, cli.r7_corpus, governance.r7_corpus_single_reader,
core.r7_corpus_taxonomy, cli.r7_corpus_holdout_verify).

## Phase 1: Setup

- [X] T001 Build the planted fixture roots in tests/fixtures/r7/corpus/: `planted/` (all six source kinds: an MG-286 run with cells, plans, wire and result.json, a report, run meta, a wire tree with summary.json, an MG-642 song folder with stages, preflight and summary, a client session; an identical duplicate, a plan hash mismatch, an A4 cell sharing a plan, a call without result, an unlisted `real-*` folder, prompt sets, frozen pins and default output caps), `conflict/` (a conflicting duplicate), `badsource/` (unknown kind) and `taxonomy/` (the MG-739 fixture shape plus a registry and a P1 results file) and `canary/` (a stage field holding the canary), with a manifest.json of file sha256 values; no path names the holdout

## Phase 2: Foundational

- [X] T002 Header include/midigenesis/analysis/corpus.h: Corpus (records as Json sorted by identity, raw rows, per-source file hashes, metadata, duplicate and uncertain counts, mismatches, offline report cells, MG-286 prompts, sources), load(root, sourcesPath), census, recordsOf(kind, source), holdout path guard, error codes corpus.source / corpus.conflict / corpus.io / corpus.parse / corpus.unredacted / corpus.holdout_path
- [X] T003 Loader and census in src/analysis/corpus.cpp: schema check `midigenesis.r6.corpus_sources.v1`, the six readers, duplicate comparison by value (research D4), labels (empty model -> null, `unrecorded-model`, `offline`), A4 plan sharing, output caps with pyjson::round(x, 6) and threshold 0.20, unlisted `real-*` folders, prompt checks and sidecar pins, census text via pyjson::dumps(v, 1) + LF
- [X] T004 Holdout path guard (research D7): refuse any root, sources file or source path containing the segments `out/r6-holdout` or the backup folder name, before any filesystem call, in src/analysis/corpus.cpp
- [X] T005 Studio registration: `void addCorpusCommands(Registry& r);` in src/cli/studio_core.h and one call in src/cli/studio_commands.cpp; handler file src/cli/studio_corpus.cpp with shared option parsing (`--root` default ".", `--sources`) and core-error to studio-code mapping per contracts/corpus-cli.md

## Phase 3: User Story 1 - census and records (P1)

Independent test: census and records of the planted root equal the corpus.py oracle.

- [X] T006 [US1] `corpus census` (--out, --check, --overwrite; --check with --out exit 2) and `corpus read` (--kind, --source; schema `mg.corpus.records/1`, count, records) handlers and catalog rows in src/cli/studio_corpus.cpp
- [X] T007 [P] [US1] core.r7_corpus in tests/r7/corpus/corpus_check.cpp: census of planted/ equals expected/census.json (JSON value equality) and its text equals expected/census.txt bytes; records equal expected/records.jsonl; conflict/ and badsource/ refuse with the oracle messages; holdout guard refuses before reading; registered in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - taxonomy (P1)

Independent test: taxonomy of the planted taxonomy root equals corpus.py; the canary root refuses.

- [X] T008 [US2] Taxonomy in src/analysis/corpus_taxonomy.cpp: guard (canaries `MG739-CANARY-UNREDACTED`, `sk-ant-`), parse_line (lint and compiler forms), stage strings, diagnostics_of, p1_records, attempts_of with turn and next rules, code rows, families, records by class/source/grade/provider, inputs, markdown taxonomy_md
- [X] T009 [US2] `corpus taxonomy` handler (--registry, --p1 FILE|none, --json-out, --md, --check, --overwrite) and catalog row in src/cli/studio_corpus.cpp
- [X] T010 [P] [US2] core.r7_corpus_taxonomy in tests/r7/corpus/corpus_check.cpp: JSON and markdown equal expected/taxonomy.json and expected/taxonomy.md bytes; canary refusal names record and field only (the message holds no canary text); registered in tests/core/CMakeLists.txt

## Phase 5: User Story 3 - holdout verify (P1)

Independent test: on a synthetic stand-in in a planted git root each state gives the corpus.py verdict.

- [X] T011 [US3] Seal verification in src/analysis/corpus_holdout.cpp: sealed.sha256 parse (line and set patterns, sorted unique paths, set hash, CR refused; io -> exit 3, malformed -> exit 5), compare, extra files, evidence-build record, the seven verdicts with not_estimable, GitQuery interface (research D5)
- [X] T012 [US3] `corpus holdout-verify` handler with a GitQuery over core::runCommand("git", {"-C", root, ...}) (log --diff-filter=A --pretty=oneline --no-abbrev-commit, since the process helper refuses a literal %; status --porcelain, merge-base --is-ancestor), git failure -> exit 3, and catalog row in src/cli/studio_corpus.cpp
- [X] T013 [P] [US3] Fake-GitQuery verdict cases (sealed, unexpected, missing, mismatch, not_committed, not_after_freeze, verified, malformed x4, unreadable) in tests/r7/corpus/corpus_check.cpp (case `holdout`, part of core.r7_corpus)
- [X] T014 [US3] cli.r7_corpus_holdout_verify in tests/r7/corpus/corpus_cli.cmake (MODE holdout): build a small synthetic stand-in (3 briefs, 3 sidecars, 2 songs, the tests/r6/holdout/standin.py layout) and a planted git root in WORK, walk the states and compare outcome and problems with the corpus.py verdicts recorded in expected/holdout.json; assert no argument or output names the holdout folder; registered in tests/cli/CMakeLists.txt for both hosts

## Phase 6: User Story 4 - attribute sidecars (P2)

Independent test: the repository's sidecars check equal; a planted edit differs.

- [X] T015 [US4] Rule r6-attr-1 in src/analysis/corpus_attributes.cpp: prompt_attributes (KEY_RE, METRE_RE, hint source text/hint), sidecar documents with the frozen WRITTEN_BY and RULE_TEXT, holdout_hash_ok, check with the two corpus.py reasons
- [X] T016 [US4] `corpus attributes` handler (check-only; --write exit 2) and catalog row in src/cli/studio_corpus.cpp
- [X] T017 [P] [US4] Attribute cases in tests/r7/corpus/corpus_check.cpp (repository sidecars regenerate byte-identical; a planted edit gives both reasons)

## Phase 7: Polish and cross-cutting

- [X] T018 Run corpus.py once (scratch script, not committed) on the T001 roots and on the recorded development sources (census --check against the committed census, taxonomy --check against the committed taxonomy: I-intermediate counts only); commit expected outputs in tests/fixtures/r7/corpus/expected/; write specs/913-mg-913-studio-corpus-census-and-read/equivalence.md (script, inputs by class, per-field verdicts, path-map row proposals, known differences)
- [X] T019 cli.r7_corpus in tests/r7/corpus/corpus_cli.cmake (MODE corpus): both hosts; census, read, taxonomy, attributes on the planted roots equal the expected outputs; exits 2, 3, 4, 5, 7; --out/--json-out/--md bytes; repeat byte-identical; no absolute path in output; the recorded-sources census --check runs only when the local sources exist (skip reason printed)
- [X] T020 governance.r7_corpus_single_reader in tests/governance/r7/corpus_single_reader_test.cmake (research D6) with a planted second reader that must fail; registered in tests/governance/CMakeLists.txt
- [X] T021 Regenerate the command catalog, studio action audit and studio.py client api block (`cmake -DCLASS=catalogs -P cmake/goldens_update.cmake`)
- [X] T022 Release build and the five named CTests through the build token
- [X] T023 Merge main, full Release ctest (group run), fix fallout; confirm corpus.py unchanged

## Dependencies

T001 before T007/T010/T017/T018; T002-T005 before story phases; T008 needs T003; T018 before T019; story handlers
before T021-T023. US1, US2, US3 and US4 are independent after Phase 2 (US2 uses the loader).

## Parallel example

T007, T010, T013 and T017 (one test file, separate cases) run beside the handlers; T011 (holdout) and T015
(attributes) touch separate source files.

## Implementation strategy

MVP: US1 (census, records). Then US3 (holdout, condition b), US2 (taxonomy) and US4 (sidecars); polish proves
equivalence and regenerates the catalogs.
