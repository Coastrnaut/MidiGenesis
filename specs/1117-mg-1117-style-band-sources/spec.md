# Feature Specification: MG-1117 Style-band sources (F43-D3)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1117 (F43-D3) Style-band sources. Source: round8-plan.md #### MG-1117 and count-record.md section 12 id D3. Scope: tools/repo_check/checks/style_band_sources.cpp (governance.r6_style_band_sources) reads the C13, C15, C16 JSON; repoint it to the merged evidence in assertionoutline.md or a pinned commit. Dependencies MG-1099, MG-1116. Start after the experiments end. Acceptance: check result identical before and after; no read of evidence/literature/C*.json; spec names the tests for each."

## Context

- `mg_repo_check style-band-sources` (`tools/repo_check/checks/style_band_sources.cpp`, CTest `governance.r6_style_band_sources` in `tests/repo_check/batches/mg-866-claims.cmake`) checks the frozen band file `docs/lab/engineering/rounds/round6/style-bands-sources.json` against the paper literature records `docs/lab/paper/evidence/literature/C13.json`, `C15.json`, `C16.json` (`loadLit`, keyed `<reason id>:<work_key>`, comparing quote and locator strictly), the metric registry and `src/analysis/metric_style.cpp`. It prints `WARN` lines for literature-only drift and ends with `style band sources: OK` or `N problems`; a self-test runs first.
- Research's merge (MG-1121) removes the `evidence/literature/C*.json` files from the working tree. Their content is summarised in `assertionoutline.md` (claims, reasons, E-lines), but the outline carries citation keys and shortened findings, not the `work_key` (DOI/arXiv id), full quote and locator fields the check compares.
- MG-1116 (citations check sources) is the predecessor: it establishes the pinned-source reader pattern for paper JSON.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, a reversible agent decision reported in the hand-back.

- Q: Which of the two targets the plan entry allows (merged `assertionoutline.md` or a pinned commit) does the check use? → A: The pinned commit. The outline lacks the `work_key`, full quote and locator fields the strict comparison needs, so reading it would weaken the check; the plan entry allows either.
- Q: How are the pinned bytes delivered to the check, given CI may use shallow clones? → A: As byte-unchanged copies under `tests/fixtures/style-bands/literature/` (`C13.json`, `C15.json`, `C16.json`) with a `pins.json` naming, per file, the source commit, original path and sha256; the check verifies each sha256 and reads only these copies. No `git` process at run time.
- Q: Is the base output compared byte for byte, including WARN lines? → A: Yes: the whole standard output and the exit code; WARN lines are part of the check's result.
- Q: Does the self-test keep using in-memory mutated copies? → A: Yes, unchanged; it mutates the copies loaded from the fixture directory instead of the working-tree files.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Same check result after the literature files move (Priority: P1)

The band file's human-reference values must stay tied to their verified literature records after the records leave the working tree.

**Independent Test**: run the check on the base commit and on the change's commit; compare its complete output (WARN, FAIL, final line, exit code).

**Acceptance Scenarios**:

1. **Given** the base commit, **When** `governance.r6_style_band_sources` runs, **Then** its output is recorded.
2. **Given** the change's commit with the three files read from the pinned source, **When** the check runs, **Then** its output and exit code equal the recorded ones byte for byte.

---

### User Story 2 - No working-tree read of the literature JSON (Priority: P1)

**Independent Test**: run the check on a root without `docs/lab/paper/evidence/literature/`.

**Acceptance Scenarios**:

1. **Given** a root without the literature folder, **When** the check runs, **Then** the result equals the recorded one.
2. **Given** a pin whose bytes do not hash to the recorded sha256, **When** the check runs, **Then** it exits 2 (input cannot be read) naming the pin.

---

### User Story 3 - Self-test still detects every planted defect (Priority: P2)

**Independent Test**: the self-test's mutation cases (changed band number, unlisted source, mismatched mapping row, missing lit link, edited quote, literature-only drift, missing C++ band) all still fire.

**Acceptance Scenarios**:

1. **Given** the change, **When** the self-test runs, **Then** every mutation is detected and no `SELF-TEST FAIL` line appears.

### Edge Cases

- Research's merged outline changes a finding's wording: the pin keeps the verified record bytes; the outline is not the comparison source (Clarifications).
- A future band-file change needs new literature: a new feature adds a new pin; this feature does not.
- A fixture copy is missing or its sha256 differs from `pins.json`: the check exits 2 naming the file and the pin commit; it never falls back to the working tree. No `git` process is needed, so shallow CI clones work (Clarifications).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST read `C13.json`, `C15.json`, `C16.json` from byte-unchanged copies under `tests/fixtures/style-bands/literature/` whose `pins.json` records `{commit, path, sha256}` per file, verifying each sha256 before use.
- **FR-002**: The check's full output and exit code MUST be identical before and after on the same band file, registry and C++ table.
- **FR-003**: After the change, the check MUST NOT open `docs/lab/paper/evidence/literature/C*.json` from the working tree.
- **FR-004**: A sha256 mismatch or a missing fixture copy MUST exit 2 with a message naming the file and pin commit.
- **FR-005**: The self-test's mutation cases MUST all still be detected.
- **FR-006**: The band file, registry and `metric_style.cpp` MUST NOT change in this feature. If another Round 8 feature (MG-1112/MG-1113) relocates the band file or the registry, the check follows that feature's new path in that feature's change; this feature changes only the literature input.
- **FR-007**: The check MUST run offline and never read `out/` or the sealed holdout.
- **FR-008**: The spec and tasks MUST name the test for each acceptance item.
- **FR-009**: The fixture directory MUST be byte-exact on every checkout: add `tests/fixtures/style-bands/literature/** -text` to `.gitattributes` (the repository uses `core.autocrlf`; the pattern of `tests/fixtures/r6/main/** -text`), so the sha256 check passes on Windows, Linux and macOS alike.

### Test map

| Acceptance item | Test |
|---|---|
| Result identical (SC-001) | `governance.r6_style_band_sources` compared with the recorded base output (new fixture `tests/repo_check/fixtures/style-band-sources/base-output.txt`) |
| No working-tree read (SC-002) | new `governance.r8_style_band_pinned` (runs the check on a copy root without the literature folder; planted pin mismatch exits 2) |
| Self-test intact (SC-003) | `governance.r6_style_band_sources` (self-test runs first) |

### Key Entities

- **Literature pin**: `{ commit, path, sha256 }` for each of C13, C15, C16, in `tests/fixtures/style-bands/literature/pins.json`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 bytes of difference in check output and the same exit code.
- **SC-002**: 0 working-tree reads of the literature JSON; the planted mismatch exits 2.
- **SC-003**: 7 of 7 self-test mutations detected.

## Assumptions

- MG-1116's pinned-source pattern is recorded first.
- The pin commit is the base commit of this feature (the commit whose output is recorded as the base); the three copies are its bytes, so the base output and the pinned run compare the same content.
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
