# Tasks: Boundary secret scanner replacing regex redaction (MG-1031)

**Input**: Design documents from `specs/1031-mg-1031-boundary-secret-scanner-replacing-regex/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/secret-scan.md, quickstart.md

**Tests**: requested by the spec (SC-001..SC-006). The oracle, golden tables and fixtures are written before the scanner
replaces the passes; the parity program runs against the old code first (it must pass trivially), then against the new.

**Start rule**: implement starts after the lead reports MG-1029's commit (merged into this branch first; new files then go
to the folder that holds `privacy.cpp`), or decides MG-1029 is not needed (research R8). Builds and tests only through the
token wrappers (`-j 8`, below-normal, ctest `--timeout 900`). Fake values only, built by concatenation; no key file opened.

## Phase 1: Setup

- [X] T001 Merge MG-1029 (commit from the lead) into the branch in one go, commit, re-run `cmake --preset windows-msvc-ninja`; record the folder of `privacy.cpp`, `claude_connect.cpp` and the base SHA in the implement commit (done as: lead decision 2026-12-09, MG-1029 not needed, no merge; files stay in `src/ai/`, base 74acb434b)
- [X] T002 Create `tests/core_standalone/redaction_regex_oracle.h`: the retired `regexPasses` of `src/ai/privacy.cpp` (verbatim patterns and order), the old `redactKey` body of `src/ai/claude_connect.cpp`, and the old `redactSecrets` rules as `std::regex` with `icase` (`sk-ant-[A-Za-z0-9_\-]{4,}`, `(bearer\s+)[^\s"',;]+`, `(x-api-key\s*[:=]\s*)[^\s"',;]+`), as `oracle::redactText`, `oracle::maskConnect`, `oracle::maskCredential`

## Phase 2: Foundational

- [X] T003 Create `include/midigenesis/ai/secret_scan.h` with the contract API (`kMaxRedactBytes = 8388608`, `kMaxRun = 256`, `replaceListed`, `replaceLongRuns`, `redactPatterns`, `MaskProfile {Connect, Credential}`, `maskKeys`, `invisibleAt`, `unicodeSpaceAt`) and a stub `src/ai/secret_scan.cpp` that compiles
- [X] T004 Register in `tests/orchestration/CMakeLists.txt` (beside `core.redaction_long_input`): program `secret_scan_check` (`core_standalone/secret_scan_check.cpp`, link `mg_core`) with tests `core.secret_scan_golden`, `core.secret_scan_unicode`, `core.secret_scan_adversarial`, `core.secret_scan_mask` (argv case name; PASS_REGULAR_EXPRESSION `secret_scan_check: OK`), and program `redaction_parity_check` with test `core.redaction_parity` (WORKING output under `${CMAKE_BINARY_DIR}/mg1031_parity`, PASS_REGULAR_EXPRESSION `redaction_parity_check: OK`, TIMEOUT 600)

## Phase 3: User Story 2 - Redaction is never weaker than before (P1)

**Independent test**: `core.redaction_parity`. (Done before US1 so every later change runs against the oracle.)

- [X] T005 [US2] Write `tests/core_standalone/redaction_parity_check.cpp`: about 120 hand cases (every family of the contract, placeholders already present, adjacent punctuation, repeated delimiters, boundary bytes, CRLF, NUL), each with its planted values; a deterministic generated corpus (fixed seed, 3,000 texts <= 4 KiB from tagged fragments); for each case run `oracle::redactText` and `mg::ai::redactText(PrivacyPolicy{})`; assert byte-identical outputs and equal `RedactionReport` counts (`secrets`, `emails`, `paths`) for texts with no `new_rule` tag (FR-012); for every case assert no planted value removed by the oracle survives in the new output; write `differences.tsv` (`id<TAB>reason<TAB>old<TAB>new`, escaped) and fail on any hand-case difference not in the expected list; print counts
- [X] T006 [P] [US2] Create `tests/fixtures/privacy/mg1031-expected-differences.tsv` (`id<TAB>reason`) with the reviewed differences (long-run rule on Windows, quoted api_key value, escaped JSON names, unterminated value, `[secret]`-prefixed value, Unicode forms); generated cases summarised as `generated:<tag>` rows
- [X] T007 [US2] Add mask-profile parity to the same program: `oracle::maskConnect` vs `secretscan::maskKeys(Connect)` and `oracle::maskCredential` vs `maskKeys(Credential)` on the hand mask table; identical outputs except listed differences
- [X] T008 [US2] Build and run `core.redaction_parity` against the unchanged `redactText` (stub scanner unused): passes with zero differences (proves the oracle equals the current product)

## Phase 4: User Story 1 - Long input redacted quickly and safely (P1)

**Independent test**: `core.redaction_long_input` (updated) and `core.secret_scan_adversarial`.

- [X] T009 [US1] Update `tests/core_standalone/redaction_long_input_check.cpp`: case 4 runs on every platform (remove the `kRegexBoundsItsComplexity` guard); new case 6: 1.2 MB text with a fake `sk-ant-` key at the start, a fake bearer token in the middle and a fake `"password"` JSON field and e-mail address at the end, all replaced; new case 7: text of `kMaxRedactBytes + 1` bytes gives exactly the withheld placeholder and one secret; case 1 expects `[long token]` and `[email]`; print each case time; when `NDEBUG` assert case 6 < 2 s and total < 30 s
- [X] T010 [US1] Implement `replaceListed` (left to right, builds a new string, non-overlapping, min length) and `replaceLongRuns` (separators: ASCII whitespace `"` `'` `<` `>` `|` `,` `;`; runs > 256 -> `[long token]`, one count each) in `src/ai/secret_scan.cpp`
- [X] T011 [US1] Implement `redactPatterns` passes 1-10 of the contract in `src/ai/secret_scan.cpp`, each anchor-driven and linear, writing a new string per pass, with exact regex semantics (research R2), counts per family
- [X] T012 [US1] Rewrite `redactText` in `src/ai/privacy.cpp`: `replaceListed` (policy + session secrets, min 4, `[secret]`) -> size check (`kMaxRedactBytes`, else withheld text, `r = before; ++r.secrets`) -> `replaceLongRuns` -> `redactPatterns` -> personal terms; remove `<regex>`, `replaceAll`, `kIcase`, `attempt`, `runWithStack` use, `kMaxDeep*`, `longestRun`
- [X] T013 [US1] Write the `adversarial` case in `tests/core_standalone/secret_scan_check.cpp`: >= 6 inputs of >= 1 MB (`sk-ant-` repeated, `Bearer ` repeated, `"password":` repeated, `@` and `.` repeated, `a@` repeated, `/a` repeated, `C:` repeated, `\\` repeated); each < 2 s when `NDEBUG`, times printed
- [X] T014 [US1] Build; run `core.redaction_long_input`, `core.secret_scan_adversarial`, `core.redaction_parity` (now old vs new): differences only those listed

## Phase 5: User Story 3 - Unicode and escaped forms (P2)

**Independent test**: `core.secret_scan_unicode`.

- [X] T015 [US3] Write the `unicode` case (>= 20 hand fixtures, expected outputs written by hand): `sk-ant-` keys split by U+200B, U+200C, U+200D, U+2060, U+FEFF, U+00AD; `Bearer` + U+00A0, U+2002, U+2009, U+202F, U+3000; `api_key` + U+FF1A / U+FF1D; `api_key="..."` and `api_key='...'`; `"api_key"` and `"password"` JSON names; an unterminated `"password": "...` value; a value `"[secret]abc"`; invalid UTF-8 inside a token; safe texts (accented path -> `[path]`, CJK lyric line, emoji, Unicode punctuation) unchanged except paths
- [X] T016 [US3] Implement `invisibleAt`, `unicodeSpaceAt` and the token continuation rule (I) and Unicode whitespace (U) in passes 2-5 and the JSON name decoding, unterminated value and exact-`[secret]` skip in pass 1, per FR-006..FR-008
- [X] T017 [US3] Build; run `core.secret_scan_unicode` and `core.redaction_parity`; add any newly reported reviewed difference to the expected list with its reason

## Phase 6: User Story 4 - One scanner for every redaction call (P2)

**Independent test**: `core.secret_scan_golden`, `core.secret_scan_mask`, `core.claude_connect`, Qt credential tests.

- [X] T018 [US4] Write the `golden` case: one table of boundary cases for the free-text profile (token at start/end, next to `(`, `)`, `,`, `;`, `"`, `'`, `}`, after `::`, `==`, several spaces; non-matches `task-antenna`, `sk-antique`, short `sk-ant-x`, `bearer` alone, `Bearerx`, `/homework` -> `[path]work`, `a@b.com.x1` -> `[email].x1`); edge cases of the spec: empty text, placeholder-only text, a `"[secret]"` JSON value (unchanged, no count), a listed secret overlapping a key token (replaced once, one count), CRLF/tab/NUL separators, exactly `kMaxRedactBytes` bytes (redacted) vs one more (withheld); and four threads redacting at once while session secrets are registered (outputs equal the single-thread outputs)
- [X] T019 [US4] Write the `mask` case: the same boundary table for `Connect` and `Credential` profiles with expected `[REDACTED]` outputs and kept prefixes; session secrets masked by both
- [X] T020 [US4] Implement `maskKeys` for both profiles in `src/ai/secret_scan.cpp` (data-model table: end sets, minimums, prefixes, 8 MiB -> marker)
- [X] T021 [US4] Replace the body of `redactKey` in `src/ai/claude_connect.cpp` with `secretscan::maskKeys(text, Connect, {trimmed key})` (marker `kKeyRedactionMarker` unchanged)
- [X] T022 [US4] Replace the token rules of `redactSecrets` in `src/qt/credentials.cpp` with a UTF-8 round trip through `secretscan::maskKeys(Credential, listed)`; keep the QString listed-secret replacement first; remove the three `QRegularExpression`s (no `apiKey"`/`api_key"` byte sequence anywhere in `src/`)
- [X] T023 [US4] Confirm `src/ai/audit.cpp` needs no code change (it calls `redactText`); note it in the implement commit
- [X] T024 [US4] Build; run `core.secret_scan_golden`, `core.secret_scan_mask`, `core.claude_connect`, `core.key_accounts`, Qt `test_credentials`, `test_credentials_multikey`, `test_key_file`, `test_ai_account` (offscreen, timeout)

## Phase 7: Polish and cross-cutting

- [X] T025 Run the targeted suite: `secret_scan|redaction|privacy|claude_connect|key_accounts|credentials|key_file|ai_account|context_minimization|audit|provider_ops|tool_result_redaction`, `^(governance|docs)\.` and the touched-area suites (`core.*ai*`, `unit.*`, `orchestration` regex from the plan); record results (expected failure: `governance.r6_evidence_build_record`)
- [X] T026 Run `mg_repo_check regex-census` (via `governance.r8_regex_census`) and confirm no row for `src/ai/privacy.cpp` or `src/qt/credentials.cpp` (SC-006)
- [X] T027 Record the parity numbers (cases, identical, reviewed differences) and timings (1.2 MB case, adversarial max) in the implement commit and the report; list every difference class for the PM and research
- [X] T028 Grep the new and changed sources for key-shaped literals and `apiKey"`/`api_key"`; confirm fake values in tests are built by concatenation

## Dependencies

- Phase 1 -> Phase 2 -> US2 (oracle first) -> US1 -> US3 -> US4 -> Polish.
- US3 and US4 touch different functions of `secret_scan.cpp`; done sequentially to keep one file owner.

## Parallel opportunities

- T006 with T005 (different files). T018/T019 (test cases) can be written while T016 is in progress.

## Implementation strategy

MVP = US2 + US1 (parity proof and the long-input fix). US3 then US4 add the Unicode forms and move the maskers.

## Phase 8: Convergence

- [X] T029 Add a removed-word check to `tests/core_standalone/redaction_parity_check.cpp`: for every case (hand, mask and generated), every input word of at least 4 bytes (split at the run separators) that does not occur in the old output MUST NOT occur in the new output; report and fail otherwise per FR-004 (partial)

## Phase 9: Convergence

- [X] T030 Add the Qt test slot `crossSurfaceRedactionParity` to `tests/qt/test_claude_cli_studio_route.cpp` (CTest `test_claude_cli_studio_route`): one text with fake values built by concatenation (key-like token, e-mail, user path, the computer name as personal term); under `defaultPrivacyPolicy()` the CLI route preview's user text (`CliStudioRoute::prepare`, no program started) and the desktop consent preview body (`previewClaudePayload`, never sent) both hold `redactText` of the text, `boundedRedacted(text, kRecordTextBytes)` equals it, and no planted value survives there or in `redactKey`/`redactSecrets` per FR-015, SC-007 (missing)
