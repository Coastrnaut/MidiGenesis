# Tasks: Brief overlap-audit tool, counts only (MG-1110)

**Input**: Design documents from `specs/1110-mg-1110-brief-overlap-audit-tool/` (plan.md, spec.md, research.md,
data-model.md, contracts/cli.md, quickstart.md)

**Tests**: required (constitution V; the spec's acceptance names CTest cases per item).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create tools/evidence/audit/ with audit.h (shared types: Fraction (i, u) with the integer line test `q*i >= p*u`, Rules, NoteList, PairResult) and register the five sources in one block at the end of the source list in tools/evidence/CMakeLists.txt
- [X] T002 Declare `std::vector<Command> auditCommands();` in tools/evidence/commands.h and append it in builtinCommands() in tools/evidence/commands.cpp (one line each)
- [X] T003 Create tests/evidence/audit/ with the driver audit.cmake (`cmake_minimum_required`, MODE parameter) and register `evidence.r8_audit_{rules,text,motif,report,key,corpus}` (label evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION `r8_audit_<mode>: OK`) in one block in tests/evidence/CMakeLists.txt

## Phase 2: Foundational (blocks every story)

- [X] T004 Implement the rules loader in tools/evidence/audit/audit_rules.cpp: raw-bytes sha256 check against `--rules-sha256` first (`evidence.refused.rules_sha256`, exit 7), then schema `mg.audit.rules/1` with every data-model field required and unknown fields refused (`evidence.validation.rules`, exit 5, naming the field); mask steps a subset of key_of, key_quality, note_octave, digits, number_words, collapse in that order
- [X] T005 Implement HMAC-SHA256 (RFC 2104 over mg_evidence's sha256) and the key reader in tools/evidence/audit/audit_rules.cpp: refuse a key file with a `.git` entry in any ancestor directory before reading it (`evidence.refused.key_in_tree`, exit 7); accept exactly 32 raw bytes or 64 hex characters with an optional trailing LF/CRLF (`evidence.validation.key`, exit 5); clear the key bytes after use
- [X] T006 Implement the brief-set reader (`mg.audit.briefs/1`: unique `id`, `class` in brief|pilot|rc1_tuning|rc1_holdout|rc1_paper|rc1_experiment|prompt_kit, unique `slot` for briefs, optional `a1`/`a10`, `metre` default 4/4, themes of `{"p":0..127,"d">0}` / `{"r">0}` events; strict UTF-8) in tools/evidence/audit/audit_commands.cpp
- [X] T007 Write the dev rules fixtures tests/evidence/audit/rules-rev-b.json (RULES rev 2026-12-09b lines, `rules_doc_sha256` of r14-audit-rules.md at c9160a445) and tests/evidence/audit/rules-88ef.json (mask key_quality + digits, word floor 0, T5 off; `rules_doc_sha256` of r14-brief-authoring.md at 88ef63c85), and the rules MODE of audit.cmake (wrong sha, one changed byte, unknown field, bad line)

## Phase 3: User Story 1 - text measures, counts only (P1)

**Independent test**: `evidence.r8_audit_text` on the pinned golden pairs.

- [X] T008 [US1] Write tests/evidence/audit/briefs-text.json with OA-1 (base text twice), OA-2 (upper case, ";" for ","), OA-5 (sentences swapped), OA-7 (both jig texts verbatim), the RULES 2.1 mask example, a fullwidth and a decomposed-accent planted case, and OA-3/OA-4/OA-6 as `text_pending_research` rows in tests/evidence/audit/goldens-text.json with the written values of both sources
- [X] T009 [US1] Implement normalisation (strict UTF-8, the NFKC compatibility table of research R4, lower case, non a-z0-9 to space, collapse) and the six mask steps in tools/evidence/audit/audit_text.cpp
- [X] T010 [US1] Implement T1-T5 per field (A1, A10, A1 + " " + A10) with `n/a` rules, flag codes `<T>-<FIELD>` and tiers from the rules in tools/evidence/audit/audit_text.cpp
- [X] T011 [US1] Implement `audit measure` (`mg.audit.measure/1`, values only) in tools/evidence/audit/audit_commands.cpp
- [X] T012 [US1] Implement the text MODE in audit.cmake: every pinned row equal to goldens-text.json under rev b, OA-7 masked 10/10 / 68/68 under rules-88ef.json, pending rows printed as `pending: OA-3 OA-4 OA-6`

## Phase 4: User Story 2 - motif measures (P1)

**Independent test**: `evidence.r8_audit_motif`.

- [X] T013 [US2] Write tests/evidence/audit/briefs-motif.json: HOOK (E5 D5 B4 R G4 A4 B4; 480 240 720 r240 240 480 1440 ticks) against HOOK +5 (AR-M2a), HOOK transposed with values doubled (AR-M2b), rest 1/2 (AR-M2c), rest removed (AR-M2d), rest one 4/4 bar (AR-M2f), rest a dotted half in 3/4 (AR-M2v), rest two bars (AR-M2w), HOOK with note k raised one semitone for k = 1..6 (AR-M2g), and two briefs sharing the run C4 D4 E4 F4 G4 A4 (E1 exempt)
- [X] T014 [US2] Implement the canonical note list, chains with the bar bridge, M2a/M2b tokens and canonical token strings (`m2a|i:n/d,...`, `m2b|i,...`) in tools/evidence/audit/audit_melody.cpp
- [X] T015 [US2] Implement exemptions E1-E3 (closed chord list from the rules) and live windows in tools/evidence/audit/audit_melody.cpp
- [X] T016 [US2] Implement M2a-8, M2a-7 (with whole 6-note chains), M2b-10 (with whole 6-9 note chains), M2c-12 (join, merge pitch classes, fold -5..+6, one-drop subsequences) and the read-list count in tools/evidence/audit/audit_melody.cpp, and add them to `audit measure`
- [X] T017 [US2] Implement the motif MODE in audit.cmake: verdicts per RULES 2.3 rows (AR-M2a/b/c/d/f/v review via M2a-7 and M2b-10; AR-M2g and AR-M2w none; the scale run none and read list 1 on each side)

## Phase 5: User Story 5 - rules by sha256 (P1)

- [X] T018 [US5] Wire the rules check into every audit command before any other input is opened (contract order) in tools/evidence/audit/audit_commands.cpp; the rules MODE of T007 covers all three commands

## Phase 6: User Story 4 - key never leaks (P1)

- [X] T019 [US4] Implement the key MODE in audit.cmake: the tool runs the RFC 4231 test case 2 HMAC known-answer check before any keyed hash (`evidence.internal.hmac_kat` on failure); when Python is present the driver recomputes the planted melody's keyed item hash (HMAC over the published `notes|p:o:d,...` string) with `python -I` hmac/hashlib from the published canonical string and compares; a planted 32-byte key in a folder outside any git tree (TEMP) is used by every command and its raw and hex forms are scanned in stdout, stderr and every file written; a key inside the repository is refused with no output written

## Phase 7: User Story 1 (report) - overlap report and log (P1)

- [X] T020 [US1] Implement `audit overlap` in tools/evidence/audit/audit_commands.cpp: pairs per FR-007a, flags, maxima per measure and source class (fractions compared exactly), read-list count, `mg.audit.report/1` written atomically, optional `--log` JSON lines (RULES 6.3 fields, keyed `match_hmac`, `fingerprint_hmac`), `--log`/`--corpus` without a key refused (exit 2)
- [X] T021 [US1] Implement the report MODE in audit.cmake: planted set, report names rules sha256 and the tool version, no 4-word run of any text, no token string and no fingerprint in the report; the log holds no text

## Phase 8: User Story 3 - corpus fingerprints (P2)

- [X] T022 [US3] Implement the note-list, MusicXML subset (research R9) and SMF skyline (research R10) readers in tools/evidence/audit/audit_readers.cpp; `.mxl` refused (`evidence.validation.input_format`)
- [X] T023 [US3] Implement `audit fingerprint` (m2a.txt, map.tsv, manifest.json; refuse a non-empty out folder) and `--corpus` reading in `audit overlap` (manifest sha256 and rules sha256 checked; `M2-corpus` per corpus id) in tools/evidence/audit/audit_commands.cpp
- [X] T024 [US3] Write tests/evidence/audit/melody.txt, melody.xml and melody.mid (one planted melody of 20 notes in three forms) and the corpus MODE in audit.cmake: three byte-identical `m2a.txt` files and equal item hashes in `map.tsv` (the source-file sha256 column differs by design), and a brief copying 16 notes of it gives one `M2-corpus` review flag

## Phase 9: Polish

- [X] T025 Add a pins-manifest rule for tests/evidence/audit/** (class input: research source pins) in tests/fixtures/pins-manifest.json
- [X] T026 Build Release through the build token and run the feature tests plus `^(governance|docs)\.` and the evidence area through the test token (`-j 4 --timeout 900`); record results here.
  Result (2026-12-09): `evidence.r8_audit_{rules,text,motif,report,key,corpus}` 6/6 passed; `^evidence\.|^governance\.|^docs\.` 344/350 passed. The first run failed `governance.r6_pin_manifest` on the five planted/provenance hashes in tests/evidence/audit; fixed with two class-input rules and the `goldens_update CLASS=pins` entries (rerun passed). The other five failures are not MG-1110's: `r6_evidence_build_record` (expected on round8 branches), `r8_dispositions` and `r8_loc_census` (missing round8 registrations and unclassified resources/design/icons paths of other features), `r8_spec_readers` (UNDECLARED tools/repo_check/checks/read_trace.cpp, not in this branch's diff) and `r6_ledger_cpp_record_diff` case 17 (the cut of the branch ledger changed by the round8/integ extends).
- [X] T027 Remove nothing outside the feature; confirm Qt-free (`governance.r7_evidence_no_qt`) and record a divergence note for S9 (MG-1110 writes three registration lines before MG-1042).
  Result: nothing outside the feature removed; `governance.r7_evidence_no_qt` and `governance.r6_test_honesty` passed. Divergence note S9: MG-1110 is not in the allocation-draft §3 S9 order; it adds one contiguous block at the end of the tools/evidence/CMakeLists.txt source list and one registration block in tests/evidence/CMakeLists.txt ahead of MG-1042, so a later S9 writer merges by appending after it.

## Dependencies

- Phase 1 then Phase 2; US1 text (T008-T012) and US2 (T013-T017) can proceed in parallel after Phase 2 (different
  files); US5 (T018) after T011; US4 (T019) after T005 and T023; report (T020-T021) after US1 and US2; US3
  (T022-T024) after T014.

## Parallel examples

- T009/T010 (audit_text.cpp) with T014-T016 (audit_melody.cpp) with T022 (audit_readers.cpp).

## Implementation strategy

MVP = US1 text + US5 rules (the OA goldens); then US2 motif, report, key, corpus. Each phase ends with a WIP commit.
