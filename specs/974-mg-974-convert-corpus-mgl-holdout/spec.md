# Feature Specification: Convert the corpus, MGL taxonomy, holdout and e13 harnesses to C++/CTest

**Feature Branch**: `feat/mg-974-corpus-harnesses` (group HC; spec directory `specs/974-mg-974-convert-corpus-mgl-holdout`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-974 (Round 7 group HC): Convert the corpus, MGL taxonomy, holdout and e13 harnesses to
C++/CTest after the corpus code moved to `studio corpus` (G6, MG-913) and E13 migrated (M7, MG-947), on the HA base
(MG-966), keeping every CTest name and verdict; holdout tests stand-in only with exact assertions (T3); holdout unseal
stays in corpus.py and is called as a subprocess (T4); research ruling on E13 real recorded data; no provider calls,
mg_core Qt-free, D/S/P inputs only."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, acceptance item (h), group row HC and the MG-974
entry. Research acceptance: `docs/lab/paper/v2/equivalence-checklist.md` section 6 (T1, T2, T3 holdout row, T4, 6.5).
Shared base: MG-966 (`specs/966-mg-966-harness-conversion-base` on `feat/mg-966-969-harness-base`): the tests/harness
helpers, `mg_r7_converted_test()`, `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`, the
assertion-map format, the mutation driver, the property snapshot and comparison, and the honesty-reasons.json rule. This
feature uses them and redefines none of them.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended reversible lead default.

- Q: Which command do the holdout tests use to verify a stand-in, given that verification moved to `studio corpus holdout-verify` while the unseal stays in corpus.py? → A: The unseal stays `python -I scripts/experiments/corpus.py holdout unseal` (retained, T4); every verify call, including the repository-mode check, uses `studio corpus holdout-verify --root <root>` (the owner of the behaviour after G6, which gives the corpus.py holdout_check document per MG-913 FR-007). Every condition stays an exact copy; the subject change is stated in both map headers, and the mutation run shows old and new agree on every case. Reversible: if research rules that T3 requires the old verify command, the verify calls switch to `corpus.py holdout verify` as a subprocess without changing any row.
- Q: How does the converted loader-parity test plant a dropped record now that E13's classification is C++ code with no Python function to monkeypatch? → A: As a planted recorded input: it dry-runs the migrated E13 on the planted root, copies the run folder, removes the first cap-hit call record from the recorded `corpus read` file of its source, updates that file's sha256 in the copy's recorded listing (same run id), and runs the E13 analysis command on the copy as a subprocess; the expected parity difference and outcome are the old test's constants.
- Q: How do the census and critique tests decide to skip when local recorded evidence is absent? → A: Test-side, by the same rule as corpus.py `missing_local_sources`: a listed source path in scripts/experiments/corpus_sources.json that does not exist under the repository root; the skip line text stays byte-identical, so the CTest skip regular expression is unchanged.
- Q: What replaces stored_subset.py, the Python builder of the stored critique subset? → A: A test-only C++ port in tests/r6/corpus/critique_stored/ that builds the subset from the records `studio corpus read` returns and the committed source files; it includes and links no product code (it may share a header with tests/r6/critique/splitter/real_recall_check.cpp only if that header is test-only). The builder network scan applies to the new builder's sources (socket, WinSock and HTTP client headers and Qt Network), with a planted copy that must be caught; stored_subset.py is deleted with its only importer.
- Q: How do the taxonomy and loader tests check "no network module" and "single reader" once corpus.py's functions are no longer called in process? → A: The no-network check scans the text of corpus.py (still present until MG-965) for the old module list and the `studio corpus` sources for network headers; the single-reader assertions run the MG-913 single-reader scan (the program or script behind `governance.r7_corpus_single_reader`) as a subprocess on the repository and on the planted root, expecting the old file lists. Both are map rows of kind `equivalent` stating the difference.

## User Scenarios & Testing *(mandatory)*

The "users" are the research reviewer who checks the converted group at merge against section 6 of the equivalence
checklist, and the engineers who rely on these CTests to guard the corpus loader, the MGL diagnostic taxonomy, the
holdout seal and the E13 telemetry census.

### User Story 1 - The holdout tests keep their exact assertions on a stand-in only (Priority: P1)

The two holdout tests guard registered behaviour (T3): the holdout is unsealed only after the evidence build, the
unseal copies exactly the sealed files, a changed or missing file stops the unseal, and verification reports each
planted state. The converted tests build the same synthetic stand-in (30 briefs, 30 target sidecars, 12 MGL songs, a
planted git root with the seal record) in a scratch folder under the build tree, run the same commands, and copy every
condition, constant and outcome string exactly. No converted test, fixture or registration names, opens, lists or hashes
the real sealed folder or its backup.

**Why this priority**: custody of the holdout is a hard rule; these are T3 files, and a conversion that cannot copy an
assertion exactly must keep that file in Python.

**Independent Test**: run `governance.r6_holdout_unsealed` and `governance.r6_holdout_after_freeze` on a Release build;
both pass with the same OK line as today; the assertion maps list 25 and 15 rows, all of kind `exact`;
`governance.r7_tests_no_holdout_names` passes with both converted tests in its scan.

**Acceptance Scenarios**:

1. **Given** a clean stand-in, **When** the converted unseal test runs, **Then** it checks the same 25 conditions as
   test_holdout_unsealed.py (72 files and the set hash, byte-identical copies, the record schema and fields, no path or
   file content in the record, verify before and after commit, a one-byte change, a changed sealed byte, a missing file,
   an invalid song copied unchanged and listed as excluded, exit codes 2, 3 and 5, and the repository state sealed or
   verified) and prints `r6_holdout_unsealed: OK` only when all 25 hold.
2. **Given** the after-freeze cases (no evidence-build record, a partially copied target, a record naming another
   commit, an unseal commit that does not descend from the evidence source commit, planted and real ledger dependants of
   MG-776, the repository holdout state), **When** the converted test runs, **Then** it checks the same 15 conditions and
   prints `r6_holdout_after_freeze: OK` only when all 15 hold.
3. **Given** a mutation case per assertion group (for example a stand-in whose seal record lists one file too many, or a
   planted ledger dependant that is not an experiment), **When** the mutation driver runs old and new, **Then** both fail.
4. **Given** the converted sources, CMake entries and fixture folders, **When** `governance.r7_tests_no_holdout_names`
   runs, **Then** it finds no reference to the sealed folder or its backup.

---

### User Story 2 - The corpus loader, census and stored critique subset stay guarded after the loader moved (Priority: P1)

The loader tests today import corpus.py in process. After G6 the loader is `studio corpus` (census, read, attributes).
The converted tests build the same fixture trees with the same planted defects (identical duplicate, conflicting
duplicate, plan hash mismatch, unknown source, missing source path, unlisted recorded folder, a hand-edited sidecar, a
changed holdout prompt file, a planted second reader) and check the same outcomes through the studio commands run as
subprocesses. The census test still regenerates the committed census from the local recorded evidence and requires byte
equality, and still skips with the same reason when the local evidence is absent. The stored critique subset is still
regenerated from the loader's records and must equal the committed manifest.

**Why this priority**: the loader is the single reader of the recorded LLM data that every migrated entry reads through.

**Independent Test**: run `governance.r6_corpus_loader`, `governance.r6_corpus_census` and
`governance.r6_critique_stored_corpus`; each passes (or skips with the old reason) with the same OK line; the maps list
49, 27 and 29 rows.

**Acceptance Scenarios**:

1. **Given** the clean fixture tree, **When** the converted loader test runs, **Then** record identities are unique, the
   grades, reasons, labels, A4 sharing, call results and census values equal the old expected constants, and no record
   carries a request id.
2. **Given** each planted defect, **When** the converted test runs, **Then** the same refusal, exit code, message
   fragment or census field is observed as in the old test.
3. **Given** the local recorded evidence is absent, **When** the census or critique test runs, **Then** it prints the
   same `SKIPPED (local evidence not available ...)` line and the CTest skip condition applies as today.
4. **Given** a planted change in one evidence file of a temporary source copy, **When** the census test runs, **Then**
   the regenerated census differs, as today.

---

### User Story 3 - The MGL diagnostic taxonomy and its redaction guard stay guarded (Priority: P2)

The two taxonomy tests build a planted fixture root and check the taxonomy document (records counted once, turn kinds,
registry join, unregistered codes, determinism and equality with the committed taxonomy.json, `--check`, a missing
source refused) and the redaction guard (a canary in a stage reason, a cell error or a P1 row refuses with exit 2; no
free text in the outputs; the committed report and table are clean; no network module in the taxonomy code). After G6
the taxonomy is `studio corpus taxonomy`.

**Why this priority**: the taxonomy feeds E50 through the pinned taxonomy.json; its tests are smaller and lower risk.

**Independent Test**: run `governance.r6_mgl_mine_diagnostics` and `governance.r6_mgl_mine_diagnostics_redaction`;
both exit 0 as today; the maps list 38 and 15 rows; the committed taxonomy.json is byte-unchanged.

**Acceptance Scenarios**:

1. **Given** the planted taxonomy root, **When** the converted test runs, **Then** the document's counts, turns,
   registry join and unregistered block equal the old expected constants, two independent fixture roots give
   byte-identical outputs equal to the committed taxonomy.json, and a missing listed source is refused with exit 2 and
   nothing written.
2. **Given** a canary planted in each of the three places, **When** the redaction test runs, **Then** each run refuses
   with exit 2 and the canary appears in no output.

---

### User Story 4 - The E13 harness checks the migrated E13 on the synthetic corpus only (Priority: P2)

test_e13.py runs the registered E13 entry through the repository runner on a planted root holding the real E13 entry
and a synthetic recorded corpus (S/P), and checks every planted count, the outcome branches (support, not_estimable,
null, contrary on a differing paper figure), the audit export arm and the privacy of the result. test_e13_loader_parity.py
checks that E13's table counts equal the loader census, that a dropped record makes the outcome contrary, and that the
E13 code opens no file itself. After M7, E13 is a short step script over recorded `studio corpus` calls and the C++
E13 analysis. The converted tests run the migrated entry through the runner as a subprocess on the same synthetic
corpus, so every outcome tally and loader refusal count is compared on S/P data only (research ruling).

**Why this priority**: E13 is a registered entry; its harness is a black box already (test_e13.py), so the conversion
is mostly mechanical, but it must wait for E13's migration.

**Independent Test**: run `research.r6_e13` and `research.r6_e13_loader_parity`; both pass with the same OK lines; the
maps list 20 and 10 rows.

**Acceptance Scenarios**:

1. **Given** the planted root with the synthetic corpus, **When** the converted test runs the entry, **Then** the six
   planted provider/class rows, the pooled primary, the stop-reason table, the cost table, the too_few list, the audit
   export completeness, the paper comparison and the privacy checks equal the old expected constants.
2. **Given** a planted recorded corpus read that drops one cap-hit call record, **When** the analysis runs, **Then** the
   parity block names the dropped record's source and kind with the table and census counts, and the outcome is
   contrary with a parity reason.
3. **Given** the E13 step script, **When** the source scan runs, **Then** it finds no direct file read and no evidence
   path, and two planted reads in a copy are both detected.
4. **Given** any converted E13 check, **When** it reads data, **Then** it reads only the synthetic planted corpus; it
   never runs E13 on the real recorded evidence.

### Edge Cases

- standin.py is still imported by tests/r6/e43/test_e43.py and tests/r6/e63/test_e63.py: it stays until their
  conversion (MG-976, MG-977) removes the last importer; only the two holdout test files are deleted here. The same
  holds for tests/r6/runner/entry_plant.py (used by the entry tests) and tmpclean.py.
- The holdout unseal is not ported by G6 (it stays in corpus.py until MG-965 and runs only after MG-769): the converted
  holdout tests call `corpus.py holdout unseal` as a `python -I` subprocess (T4), exactly as today.
- The census and critique tests read local recorded evidence that is not in git: the skip line and the CTest skip
  regular expression stay byte-identical, and a skip can never be counted as a pass.
- `governance.r6_mgl_*` matches many already-C++ MGL tests; only the two taxonomy tests convert, and all other
  `governance.r6_mgl_*` tests must keep passing unchanged.
- The taxonomy test's `--write` mode (it regenerates the committed taxonomy.json from the planted root) is kept in the
  converted program as a tool mode, never run by CTest; the committed file stays byte-unchanged (FR-012).
- An old assertion whose input is a tracked repository file (the real ledger's MG-776 dependants, the committed census,
  the committed taxonomy report and table, the committed manifest): its inverted-condition mutation case reaches both
  sides through a mirrored copy of the needed subtree in the case's work folder (both sides run with that copy as their
  repository root); a case that cannot reach the old side at all is logged with its reason and does not count as
  passed; tracked files are never edited.
- The taxonomy tests have no pass pattern today (exit-code judged): they keep that pass condition (T2), print an OK line
  anyway, and exit non-zero on any failure.
- An old assertion that rests on a corpus.py internal (for example the holdout prompt hash helper or the single-reader
  scan function) is re-expressed through the command that took over the behaviour after G6 and is a map row of kind
  `equivalent` stating what differs; T3 files allow `exact` rows only.
- A chore (C31) changes a timeout or RUN_SERIAL on main while the group is open: the property snapshot is retaken from
  main after the group's last `git merge main`.
- M7 re-points the E13 tests at the pre-migration export (MG-947 FR-014, research B2); the converted E13 tests replace
  those re-pointed files, and the mutation run uses the re-pointed old files as the old side.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The CTests `governance.r6_corpus_loader`, `governance.r6_corpus_census`,
  `governance.r6_critique_stored_corpus`, `governance.r6_mgl_mine_diagnostics`,
  `governance.r6_mgl_mine_diagnostics_redaction`, `governance.r6_holdout_unsealed`, `governance.r6_holdout_after_freeze`,
  `research.r6_e13` and `research.r6_e13_loader_parity` MUST be backed by C++ test programs or cmake -P scripts with the
  same name, labels, RUN_SERIAL, timeout, working directory, skip condition and pass condition as on main at implement
  time (T2), each inside the same CMake guard as on main.
- **FR-002**: Each converted test MUST be registered through the HA registration helper with its subject, its allowed
  includes and links, its fixture folders and its old harness; none MAY include or link the code it checks (the
  `studio corpus` implementation, the E13 analysis code or the mg_evidence code) (T1).
- **FR-003**: Expected values MUST come only from the old tests' hand-written constants, sha256-pinned or committed
  fixtures (the committed census, taxonomy.json, the stored critique manifest, the seal record format) or an independent
  test-only reference in tests/ that never calls, includes or links the subject.
- **FR-004**: The subject of each converted test MUST be the command that owns the behaviour after its migration, run as
  a subprocess: `studio corpus census|read|attributes|taxonomy|holdout-verify` (MG-913) for the corpus, taxonomy and
  holdout-verify assertions; `python -I scripts/experiments/corpus.py holdout unseal` for the unseal (retained, T4);
  the migrated E13 entry run through the repository runner for the E13 assertions. The subject of every converted file
  MUST be named in its assertion map header.
- **FR-005**: The holdout tests MUST copy every condition, constant, outcome string, exit code and file count exactly
  (T3: 25 and 15 `exact` rows); MUST build the synthetic stand-in only in a scratch folder under the build tree; and
  MUST NOT name, open, list, copy or hash the sealed holdout folder or its backup. Their repository-mode check reads only
  the committed seal record folder through the verify command.
- **FR-006**: The holdout stand-in builder MUST produce the same files, bytes, seal record format and git history steps
  as standin.py (an independent test-only port); standin.py itself MUST stay while any other test imports it.
- **FR-007**: The E13 converted tests MUST read only the synthetic planted corpus (S/P): every outcome tally, loader
  refusal count and parity count is compared on that corpus only, never on real recorded data (research ruling); no
  converted E13 check runs E13 on the real recorded evidence: the planted root's sources file lists only the synthetic
  fixture sources written under the planted root (ev/MG-286/real-claude-fixture, ev/MG-375/real-local-fixture,
  ev/MG-642/real-song-fixture) and the pinned audit fixture.
- **FR-008**: An old assertion that rests on retained Python in process MUST stay in a residual Python file in the same
  folder, run by the converted test as a `python -I` subprocess whose OK line it requires; an assertion on migrating
  Python MUST be re-expressed through the migrated command. Each is a map row stating where it lives and what differs.
  A residual subprocess that exits non-zero or prints no OK line makes the converted test fail.
- **FR-008a**: Holdout verification in the converted holdout tests MUST use `studio corpus holdout-verify` and the
  unseal MUST use `corpus.py holdout unseal` as a subprocess; both map headers state this subject split.
- **FR-008b**: The loader-parity dropped-record case MUST be a planted copy of a dry-run folder whose recorded
  `corpus read` file lacks one cap-hit call record and whose listing carries the copy's sha256 under the same run id; the
  E13 analysis command reads it as a subprocess.
- **FR-008c**: The census and critique skip decision MUST use the corpus.py `missing_local_sources` rule computed by the
  test (listed source paths absent under the repository root) and print the old skip line byte-identically.
- **FR-008d**: stored_subset.py MUST be replaced by a test-only C++ builder over `studio corpus read` output and the
  committed source files; the network scan MUST cover the new builder's sources with one planted network include.
- **FR-009**: For each converted file an assertion map MUST list one row per old assertion site (counting rule: each
  `self.assert*`, `self.fail`, `c.expect` and `c.check` call site), never below the inventory count; every planted case
  MUST exist with the same inputs and the same planted count. An assertion group is one unittest `test_*` method of the
  old file, or for the Checks-style files (holdout, e13) one commented acceptance block (`# AC1 ...`, `# Edge: ...`,
  `# FR-007 ...`, `# falsifier ...`); each map row names its group.
- **FR-010**: A mutation run with the HA driver MUST show old and new both passing the baseline and both failing every
  mutation case (every planted case plus one inverted condition per assertion group), logged per case.
- **FR-011**: The OK-line rule: each converted test with a pass pattern prints its OK line only when every assertion
  held; the exit-code-judged taxonomy tests exit non-zero on any failed assertion; each test has a planted failing case.
- **FR-012**: Pinned fixtures (tests/r6/mgl/taxonomy/taxonomy.json, tests/r6/critique/stored/manifest.json, the committed
  census docs/lab/engineering/rounds/round6/results/corpus-census.json, the committed taxonomy report and table
  (docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md and results/mgl-error-taxonomy.json), tests/fixtures/r6/e13/mock-session-audit.json, tests/fixtures/r6/holdout/sealed.sha256) MUST stay
  byte-unchanged.
- **FR-013**: An old Python harness MUST be deleted only in the same change that adds its replacement with its map, its
  mutation log and its property comparison; helpers still imported elsewhere stay; honesty-reasons.json and the
  no-python-tooling pending list MUST follow the additions and removals in that change. The `python-checks` keys removed
  are test_corpus_loader.py, test_corpus_census.py, test_critique_stored_corpus.py, test_holdout_unsealed.py,
  test_holdout_after_freeze.py, test_e13.py and test_e13_loader_parity.py (the converted programs fall under
  `test-runners`); the exit-code-judged taxonomy tests have no key.
- **FR-014**: Each harness family MUST convert only after its subject migrated: corpus, critique stored, taxonomy and
  holdout after MG-913 (G6) is on main; e13 after MG-947 (M7) is on main; all after MG-966 (HA) is on the branch.
- **FR-015**: Inputs D, S and P only; never registered mode, the sealed holdout or its backup; no provider calls and no
  network connection; mg_core stays Qt-free and no product source (src/, include/, tools/) changes.

### Key Entities

- **Converted test**: a C++ program or cmake -P script with its HA registration (subject, allow-lists, fixtures, old
  harness).
- **Assertion inventory**: the per-file count of old assertion sites, below.
- **Assertion map, mutation log, property snapshots**: per the HA contracts, under this feature's `evidence/` folder.
- **Holdout stand-in**: the synthetic sealed folder and planted git root built in a scratch folder.
- **Residual Python file**: a small file holding only assertions that need retained Python in process.

### Assertion inventory (old files, counted on main 2026-12-07)

| Old file | Sites | CTest | Subject after migration |
|---|---:|---|---|
| tests/r6/corpus/test_corpus_loader.py | 49 | governance.r6_corpus_loader | `studio corpus read/census/attributes` |
| tests/r6/corpus/test_corpus_census.py | 27 | governance.r6_corpus_census | `studio corpus census` |
| tests/r6/corpus/critique_stored/test_critique_stored_corpus.py | 29 | governance.r6_critique_stored_corpus | stored-subset regeneration over `studio corpus read` |
| tests/r6/mgl/taxonomy/test_mine_diagnostics.py | 38 | governance.r6_mgl_mine_diagnostics | `studio corpus taxonomy` |
| tests/r6/mgl/taxonomy/test_mine_diagnostics_redaction.py | 15 | governance.r6_mgl_mine_diagnostics_redaction | `studio corpus taxonomy` |
| tests/r6/holdout/test_holdout_unsealed.py | 25 (T3) | governance.r6_holdout_unsealed | corpus.py holdout unseal; `studio corpus holdout-verify` |
| tests/r6/holdout/test_holdout_after_freeze.py | 15 (T3) | governance.r6_holdout_after_freeze | corpus.py holdout unseal; `studio corpus holdout-verify` |
| tests/r6/e13/test_e13.py | 20 | research.r6_e13 | migrated E13 through the runner |
| tests/r6/e13/test_e13_loader_parity.py | 10 | research.r6_e13_loader_parity | migrated E13 analysis and step script |
| helpers: fixture.py (removed with its last importer); stored_subset.py (stays for E48), e13_fixture.py and entry_plant.py (stay for MG-947's test_e13_entry.py), standin.py (stays for e43/e63) | - | - | - |

Total: 228 assertion sites.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(governance\.r6_corpus_census|governance\.r6_corpus_loader|governance\.r6_critique_stored_corpus|governance\.r6_mgl_.*|governance\.r6_holdout_unsealed|governance\.r6_holdout_after_freeze|research\.r6_e13|research\.r6_e13_loader_parity)$"`
  passes (the census and critique tests may skip with the old reason where local evidence is absent).
- **SC-002**: 100% of the 228 old assertion sites are mapped; zero dropped or merged; the 40 holdout rows are all exact.
- **SC-003**: 100% of mutation cases fail on both sides and 100% of baselines pass on both sides.
- **SC-004**: Zero property differences for the nine names; no CTest name removed in the `ctest -N` list diff.
- **SC-005**: Zero converted tests include or link the code they check; zero name the sealed holdout or its backup.
- **SC-006**: Zero E13 assertions are evaluated on real recorded data.

## Assumptions

- MG-913's commands give corpus.py's documents (MG-913 FR-003..FR-007), so the old expected constants apply unchanged.
- corpus.py stays until MG-965 removes its moved parts; the holdout unseal stays in it until then.
- MG-966 is on the branch before implement; the HB planted-root helper (MG-970) is used for the E13 planted root if it
  covers an entry root, otherwise a test-local planter in tests/r6/e13/ is written.
- No residual Python file is expected for MG-974: every in-process use of corpus.py or analysis.py in the old files maps
  to a migrated command (clarifications); if implement finds one that cannot, FR-008 applies and the map names the file.
- Python stays available at test time for the unseal subprocess, residual files and the old side of the mutation run.
- The MGL taxonomy harness depends on G6 only; M3 (E44) does not touch it, and E50 (M5) only reads the pinned
  taxonomy.json.
