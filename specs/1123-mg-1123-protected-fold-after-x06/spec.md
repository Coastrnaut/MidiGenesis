# Feature Specification: MG-1123 Protected fold after X06 and the legal moves (F43-E)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1123 (F43-E) Protected fold after X06 and the legal moves. Source: round8-plan.md #### MG-1123 and count-record.md section 12 id E. Scope: 205 fold paths and the 3 legal moves, by the steps of count-record.md section 10, in signed waves; also needs the X06 closeout and amendment 11 a. Legal moves, owner 2026-12-10 09:42 EST (PM session), verbatim: 'Approve the moves (Recommended)': dependencies.json moves out of docs/, and the GFDL and LGPL texts fold complete into THIRD_PARTY_NOTICES; the MIT license is unchanged. The 5 engineering registration files are not folded here (MG-1124). Dependencies MG-1113, MG-1121, MG-1100. Start: X06. Acceptance: locator check green for every folded path; owner approval per path recorded; archive tag only on its separate authorization; registration files byte-unchanged; the GFDL and LGPL texts complete in THIRD_PARTY_NOTICES and the MIT license byte-unchanged; no reader of the old dependencies.json path; the spec names the tests for each."

## Context

- Count record 1 (MG-1099, commit 597bcf918, `disposition-list.tsv`) marks 205 protected rows for the fold after X06: R04 frozen records 25 (`docs/lab/engineering/rounds/round6/{evidence-build.json, evidence-build-preconditions.json, freeze-env.json, qt-listing.txt}` and `rounds/round6/contracts/**`, less the registration files), R08 ledger-cited evidence 122 (a `docs/` path named exactly in `.autonomy/ledger.json`), R09 pinned RC1 inputs 58 (`docs/lab/round6/**`, `docs/lab/engineering/protocol/**`; the 24 E17 transition variants move unchanged to `tests/fixtures/`, owner 2026-12-09 Q1 A).
- Count record section 10 lists the steps: X06 closeout and research's verdict; amendment 11 a in CLAUDE.md; readers first (src, include, tools, tests, cmake, scripts, .github, ledger tools), with ledger-cited evidence read from git objects at the recorded commit; a locator row per folded path held in an existing kept document; a C++ locator verifier under `tools/repo_check` that passes before the first fold; an archive tag only on its separate authorization; small signed waves, the owner approving each path, each wave re-counted as a new count record; unresolved or live-pinned files stay.
- Legal files today: `LICENSE` (MIT, repository root), `docs/licenses/THIRD_PARTY_NOTICES.md`, `docs/licenses/dependencies.json`, `docs/licenses/texts/GFDL-1.3.txt`, `docs/licenses/texts/LGPL-3.0.txt`.
- Readers of the legal files: `cmake/MidiGenesisInstall.cmake` installs `THIRD_PARTY_NOTICES.md` and falls back to `docs/licenses/texts/<name>` for the LGPL-3 and GFDL-1.3 texts it ships when the runner's own copies are missing (also described in `.github/workflows/macos-ci.yml`); `tools/repo_check/checks/sbom.cpp` and `distribution.cpp` read `dependencies.json` and the notices; `tests/cmake/musicxml_xsd_skip_reason_check.cmake` reads both; `src/export/package.cpp` writes the string `see docs/licenses/dependencies.json` into package metadata; `tests/repo_check/r6-281/repo/docs/licenses/dependencies.json` is a frozen test-input copy (pinned in `tests/fixtures/pins-manifest.json`).
- The 8 registration files of count record rule R03 (the `tools/ledger/repath.cpp` list, every tracked `*frozen.json` and the paths they name) are never folded here; the 5 engineering ones fold only under MG-1124.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, a reversible agent decision reported in the hand-back.

- Q: Where does `dependencies.json` go? → A: `resources/licenses/dependencies.json` (MG-1113's convention: `resources/` for product data; a `.json` outside `docs/` is out of the count's scope). Its bytes are unchanged; `sbom.cpp`, `distribution.cpp` and `musicxml_xsd_skip_reason_check.cmake` are repointed in the same commit; the frozen test-input copy under `tests/repo_check/r6-281/` stays as it is (pinned).
- Q: Does `THIRD_PARTY_NOTICES.md` stay at `docs/licenses/`? → A: Yes; only the two texts fold into it. Keeping its path keeps the install rule and the distribution check unchanged; the count record's step 9 already counts it as one of the 2 kept legal files.
- Q: How does the install still ship the full LGPL-3 and GFDL-1.3 files once the separate copies are gone? → A: The texts sit in the notices between marker lines `<!-- BEGIN LICENSE TEXT <file name> sha256=<hex> -->` and `<!-- END LICENSE TEXT <file name> -->`, byte for byte (LF); `cmake/MidiGenesisInstall.cmake` extracts the block, checks its sha256 and installs it under the original file name. A mismatch fails the configure step, never installs a wrong licence.
- Q: Does the string `see docs/licenses/dependencies.json` that `src/export/package.cpp` writes into package metadata change? → A: Yes, to `see resources/licenses/dependencies.json`. This changes exported package bytes, so it is an explicit, recorded output change: any golden or pin that holds the string is updated in the same commit with a reason line, as the pin rule requires.
- Q: Where are the engineering locator rows kept? → A: In the history section of MG-1100's engineering manual volume (count record section 10 step 5); research rows in the paper README's RC1 closeout section. Both are existing kept documents, so the table costs no file. The verifier reads rows from both.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A folded file stays provable (Priority: P1)

**Independent Test**: fold one wave on a branch and run the locator verifier.

**Acceptance Scenarios**:

1. **Given** a folded path, **When** `governance.r8_locator_rows` runs, **Then** its locator row (path, last commit, blob id, sha256, new home) resolves from git objects: the blob exists at that commit and its sha256 equals the row.
2. **Given** a planted row with a wrong sha256 or a commit that lacks the blob, **When** the verifier runs, **Then** it fails naming the row.
3. **Given** a frozen record that names a folded path, **When** a reader follows it, **Then** the record is byte-unchanged and the path resolves through the locator table.

---

### User Story 2 - Nothing still reads a folded path (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a wave, **When** the reader search runs over src, include, tools, tests, cmake, scripts, .github, CMakeLists.txt and CMakePresets.json, **Then** no reader of any path in the wave remains (ledger-cited evidence is read from git objects by the ledger tools).
2. **Given** `tests/fixtures/pins-manifest.json` and the holdout-seal check, **When** the wave lands, **Then** both still pass.

---

### User Story 3 - The legal moves keep the licences complete (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the change, **When** `THIRD_PARTY_NOTICES.md` is read, **Then** it holds the GFDL-1.3 and LGPL-3.0 texts complete, each byte-identical to the base copies between fixed begin and end marker lines.
2. **Given** an install on a runner without its own LGPL-3 or GFDL-1.3 copy, **When** the package is built, **Then** the installed licence files are byte-identical to the base copies (extracted from the notices).
3. **Given** the change, **When** `LICENSE` is hashed, **Then** it is byte-unchanged.
4. **Given** the moved `dependencies.json`, **When** the reader search runs, **Then** no reader of `docs/licenses/dependencies.json` remains (the frozen test-input copy under `tests/repo_check/r6-281/` excepted).

---

### User Story 4 - Waves are signed and counted (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a wave, **When** it lands, **Then** the owner's approval for each path is recorded verbatim with time, and a new count record is written on the wave commit (record 1 is never edited).
2. **Given** an archive tag, **When** no separate owner authorization exists, **Then** no tag is created or pushed.

### Edge Cases

- A shallow checkout lacks a locator row's commit: the verifier fails naming the row (FR-014).
- A wave fails its checks after landing: revert commit, no count record, retry as a new wave (FR-015).
- A fold path is still live-pinned (pins manifest, holdout seal, a gated spec) or has an unmigrated reader: it stays and counts; the wave goes without it.
- An R08 path the ledger names for a pass record: the ledger tools resolve it from git objects at the recorded commit before the path leaves.
- R09 Python tools under `docs/lab/round6/tools/`: they fold like other R09 files (content by git ref); none may be a live reader at fold time.
- The holdout: no holdout path is listed, read or hashed; every name list is filtered through `grep -iv holdout` and every find prunes `out/r6-holdout`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The fold MUST start only after X06 closeout, research's closing verdict and amendment 11 a in CLAUDE.md are recorded.
- **FR-002**: A C++ check `mg_repo_check locator-rows` (CTest `governance.r8_locator_rows`) MUST resolve every locator row from git objects and MUST pass, with a planted-row self-test, before the first fold.
- **FR-003**: Each of the 205 fold paths MUST leave only with a resolving locator row, in a wave whose paths the owner approved one by one.
- **FR-004**: Before a path leaves, every reader of it MUST be repointed or removed. Reader search scope: src, include, tools, tests, cmake, scripts, .github, CMakeLists.txt, CMakePresets.json; exact path string; the locator tables and the listed frozen test-input copies excepted.
- **FR-005**: The registration files (R03 list) MUST stay byte-unchanged (`mg_ledger registration-unchanged`).
- **FR-006**: The GFDL-1.3 and LGPL-3.0 texts MUST be folded complete into `docs/licenses/THIRD_PARTY_NOTICES.md` between `BEGIN/END LICENSE TEXT` marker lines carrying the sha256; the install MUST extract, verify and ship them byte-identical under their original file names.
- **FR-007**: `LICENSE` MUST stay byte-unchanged.
- **FR-008**: `dependencies.json` MUST move byte-unchanged to `resources/licenses/dependencies.json` with every reader repointed in the same change; the package metadata string in `src/export/package.cpp` changes with it as a recorded output change (goldens and pins updated with a reason).
- **FR-009**: Each wave MUST be followed by a new count record; record 1 is never edited.
- **FR-010**: No archive tag MUST be created without the owner's separate authorization.
- **FR-011**: The 24 E17 transition variants MUST move unchanged to `tests/fixtures/` (owner Q1 A) with their `manifest.sha256` still verifying.
- **FR-012**: The holdout rule MUST hold for every listing and search the fold performs.
- **FR-013**: The spec and tasks MUST name the test for each acceptance item.
- **FR-014**: `governance.r8_locator_rows` MUST fail (never skip) when a row's commit or blob is absent; CI jobs that run it use a full-history checkout (`fetch-depth: 0`, as the ledger audit jobs already do).
- **FR-015**: A wave whose checks fail after its commit MUST be undone with a revert commit (no history rewrite); its count record is not written and its approvals stay recorded for the retry.

### Test map

| Acceptance item | Test |
|---|---|
| Locator check green (SC-001) | new `governance.r8_locator_rows` (with planted wrong-sha and missing-blob rows) |
| No reader left (SC-002) | new `governance.r8_fold_readers` (`mg_repo_check fold-readers` over the wave lists); `governance.*` pins and holdout-seal tests |
| Registration byte-unchanged (SC-003) | `mg_ledger registration-unchanged`; `governance.ledger_*` repath tests |
| Licence texts complete, MIT unchanged (SC-004) | new `governance.r8_licence_texts` (marker extraction equals the base sha256; `LICENSE` sha256); install test `packaging.licence_files` (installed files byte-identical) |
| No reader of old `dependencies.json` (SC-005) | `governance.r8_fold_readers` with the legal move list; `governance.sbom*`, `governance.distribution*`, `regression.musicxml_xsd_skip_reason` |
| Approval and count per wave (SC-006) | wave record review in the implement notes; MG-1126 count check on each wave commit |

### Key Entities

- **Locator row**: path, last commit (40 hex), blob id, sha256, new home.
- **Wave**: list of paths, owner approval per path (verbatim, time), commit, new count record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of folded paths have a resolving locator row; 2 of 2 planted bad rows caught.
- **SC-002**: 0 readers of any folded path.
- **SC-003**: 0 registration file bytes changed.
- **SC-004**: 2 of 2 licence texts byte-identical inside the notices and on install; `LICENSE` unchanged.
- **SC-005**: 0 readers of `docs/licenses/dependencies.json` outside the frozen test-input copy.
- **SC-006**: 1 owner approval per folded path; 1 new count record per wave.

## Assumptions

- MG-1113 has moved the machine-read resources, MG-1121 has landed the paper, MG-1100 has written the content homes (manual history section for engineering locator rows).
- Legal files are owner-owned; the owner's 09:42 EST words approve the three legal moves; each folded path still needs its own approval.
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
