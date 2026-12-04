# Feature Specification: RP-174 Source register validator spec

**Feature Branch**: `research/paper` (no new branch; research ledger feature RP-174)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-167 found docs/lab/engineering/research/sources.json conflicts in 117 of 341 merges and source-register.md in 91. Engineering decided: source-register.md gets merge=union; sources.json moves to JSON Lines or one file per entry; a duplicate-id validator guards both. Research drafts the spec with the layout decision, migration and reader shim, the validator rules, messages, exit codes, ctest name and fixtures, a prototype validator and a replay of the historic conflicted merges under the new layout, and acceptance tests engineering can implement. Doc-only research; no product changes."

## Clarifications

### Session 2026-12-03

- Q: Do findings already present on the current register (pre-existing damage) block the new test, or are they allowlisted? → A: They block it: the implementing feature fixes them in the same change before enabling the test; there is no allowlist file.
- Q: Do warnings fail the CTest run? → A: No. Warnings are printed and the exit code stays 0; `--strict` turns warnings into failures and is not used by CTest.
- Q: Which replayed clean merges count as "flagged by the validator"? → A: Those whose merged result has at least one ERROR finding that neither parent has, comparing findings by rule and detail with line numbers removed.
- Q: Does the new validator also check that the markdown and JSON registers list the same ids? → A: No. That drift check already exists in `scripts/research_check.py` (CTest `governance.research_register`) and stays there; the new validator checks duplicates and union damage only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Layout decision with evidence (Priority: P1)

The engineering lead wants one recommended layout for the machine-readable register (JSON Lines or one file per entry), justified by merge behaviour, the impact on every script and test that reads the register, diff readability and line endings, with migration steps and a reader-compatibility shim, so the move can be implemented in one scoped change.

**Why this priority**: Every other part (validator inputs, replay, tests) depends on the layout.

**Independent Test**: The spec document names one layout, lists every reader found by a repository-wide search for the register file name on the audited revision, and gives numbered migration steps; the reference converter round-trips the current register without loss.

**Acceptance Scenarios**:

1. **Given** the audited revision, **When** the lead reads the decision section, **Then** it names the chosen layout, the rejected one, and a comparison over the four criteria (merge behaviour, readers, diff readability, line endings) with measured numbers where available.
2. **Given** the reader list, **When** the lead compares it with a fresh repository search for the register file name in scripts, tests and build files, **Then** no reader is missing.
3. **Given** the current register, **When** the reference converter turns it into the new layout and back, **Then** the result equals the original data.

---

### User Story 2 - Validator rules, messages and exit codes (Priority: P1)

The engineering lead wants an exact specification of the duplicate validator: inputs and command line, each rule with its severity and message text, exit codes, the CTest name and positive and negative fixtures, so the validator can be ported without design decisions.

**Why this priority**: The union driver hides conflicts; without the validator, duplicates merge silently.

**Independent Test**: The reference prototype's self-test runs every fixture in the spec and prints the exact messages listed in the spec; the prototype run on the current register reports only the findings the spec lists as pre-existing.

**Acceptance Scenarios**:

1. **Given** a register with two records carrying the same id, **When** the validator runs, **Then** it prints `ERROR sources.duplicate_id: <id> at lines A and B` and exits 1.
2. **Given** two records whose DOIs differ only by case or a `https://doi.org/` prefix, **When** the validator runs, **Then** it reports `sources.duplicate_doi` with the normalized DOI.
3. **Given** two records with the same arXiv identifier and different versions, **When** the validator runs, **Then** it reports `sources.duplicate_arxiv` with the version-free identifier.
4. **Given** two records with the same normalized title and year, **When** the validator runs, **Then** it prints a `WARNING sources.similar_title` line and exits 0 unless strict mode is on.
5. **Given** a union-merged markdown register with a repeated entry heading, a repeated table row or a row with the wrong cell count, **When** the validator runs, **Then** it reports the matching `register.*` rule with line numbers and exits 1.

---

### User Story 3 - Replay of historic conflicts (Priority: P2)

The engineering lead wants to know how many of the 117 and 91 historic conflicted merges would still conflict under the new layout, and how many would merge cleanly but leave duplicates that the validator catches, so the benefit and the residual manual work are known before the change.

**Why this priority**: It turns the decision into a measured prediction.

**Independent Test**: Re-running the replay script on the same merge list reproduces the counts in the spec document.

**Acceptance Scenarios**:

1. **Given** the RP-167 list of conflicted merges, **When** the replay runs, **Then** for each merge it rebuilds base and parent versions in the legacy layout (control), JSON Lines with union, JSON Lines without union and one file per entry, and the markdown with and without union, and records conflict or clean.
2. **Given** a clean replayed merge, **When** the validator checks the merged result, **Then** findings not present in either parent (compared by rule and detail with line numbers removed) are counted as new and grouped by rule; a merge with at least one new ERROR counts as flagged.
3. **Given** the control arm, **When** the replay finishes, **Then** the number of control conflicts is reported so the fidelity of the replay against RP-167 is visible.

---

### User Story 4 - Acceptance tests for engineering (Priority: P3)

The engineering lead wants a list of acceptance tests (name, input, expected output) that the implementing feature adds, so the port is verified the same way the prototype was.

**Why this priority**: Converts the spec into a gate.

**Independent Test**: Each listed test names its fixture and its exact expected message or exit code.

**Acceptance Scenarios**:

1. **Given** the acceptance test list, **When** engineering implements it, **Then** every rule in the rule table has at least one negative test and the clean register has one positive test.

### Edge Cases

- Both branches allocate the same new id for different sources: in the one-file-per-entry layout this is an add/add conflict on `sources/<id>.json` at merge time; in the JSON Lines alternative the union keeps both lines and the validator reports `sources.duplicate_id`. Resolution is a manual renumbering either way.
- Both branches edit the same record: per-entry files merge field by field (a real overlap conflicts normally); JSON Lines with union keeps both whole lines, reported as `sources.duplicate_id`.
- A copied entry file whose `id` was not changed: reported as `sources.id_mismatch` and `sources.duplicate_id`.
- A file ends without a final newline (JSON Lines alternative): a union merge can join two records on one line; reported as `sources.no_final_newline` before the merge and `sources.parse_error` after it.
- CRLF on one side and LF on the other: for the union-merged markdown the lines differ only by a carriage return, so the union keeps both; the layout pins LF in `.gitattributes` and the validator strips carriage returns before comparing.
- Conflict markers committed by mistake: reported as `sources.parse_error` (entry files) or `register.conflict_marker` (markdown).
- Both layouts present after a partial migration: reported as `sources.legacy_file_present`.
- Records legitimately sharing a URL (living documents cited per claim): not a rule; only DOI, arXiv id and id are errors, title plus year is a warning.
- Merges with several merge bases: the replay uses the first base and reports how many merges had more than one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The spec document MUST name one layout for the machine-readable register and justify it over the alternative by merge behaviour, reader impact, diff readability and line endings.
- **FR-002**: The spec document MUST list every script, test and build file that reads the register on the audited revision (origin/main hash recorded in the document), found by a repository-wide search, with the change each needs.
- **FR-003**: The spec document MUST give numbered migration steps, a rollback step (the inverse conversion back to the legacy file, data-equal to the original; only feature-map key order may change) and a reader-compatibility shim that returns the legacy data shape from the new layout.
- **FR-004**: The spec document MUST define the validator command line (inputs, options), exit codes (0 clean, 1 findings, 2 usage or I/O error) and the CTest name `governance.source_register_duplicates`.
- **FR-005**: The spec document MUST define these rules with severity and exact message format: duplicate id; duplicate DOI after normalization (lowercase, strip `https://doi.org/`, `http://doi.org/`, `dx.doi.org` and `doi:` prefixes); duplicate arXiv id ignoring version; same normalized title plus year as a warning; and union-merge damage in the markdown register (duplicate entry heading, duplicate table row, duplicate table key, broken table row, duplicate heading, duplicate field in one entry, conflict markers).
- **FR-006**: The spec document MUST list positive and negative fixtures for every rule, and the prototype's self-test MUST reproduce the exact message of each.
- **FR-007**: A reference prototype validator and converter MUST exist under `docs/lab/eng-support/tools/rp174_*.py`, standard library only, offline, not wired into tests.
- **FR-008**: A replay script MUST replay every RP-167 conflicted merge that touched either register file with `git merge-tree --write-tree` under the control and proposed layouts, write its results to the gitignored `out/eng-support/rp174/replay.json`, and leave the repository object store unchanged.
- **FR-009**: The spec document MUST report: control conflicts, conflicts remaining under each proposed arm, clean merges with new validator errors (by rule), and clean merges whose id set equals the historic resolution.
- **FR-010**: The spec document MUST list acceptance tests engineering can implement, each with fixture and expected output.
- **FR-011**: The spec document MUST report the validator findings on the current register (pre-existing duplicates or damage) so the implementing feature fixes every ERROR finding in the same change before enabling the test (no allowlist); WARNING findings are listed and do not block.
- **FR-013**: Warnings MUST NOT change the exit code unless `--strict` is given; CTest runs without `--strict`.
- **FR-014**: The validator MUST NOT duplicate the markdown/JSON id drift check owned by `scripts/research_check.py`.
- **FR-012**: Research MUST NOT change src/, scripts/, tests/, CMake files, presets, `.gitattributes` or docs/lab/engineering, MUST NOT create MG ids, and MUST NOT use the network.

### Key Entities

- **Register record**: one source (id `S` plus 3 or 4 digits, title, authors, year, venue, DOI, URL, claim and decision fields), one feature-map entry (feature id, source ids, rationale), one excluded candidate, or the header.
- **Finding**: severity (ERROR or WARNING), rule code, detail with line numbers.
- **Replayed merge**: merge commit, parents, merge bases, per-arm outcome (conflict or clean, new findings, id-set agreement with the historic resolution).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the rules in FR-005 have at least one negative fixture whose exact message the prototype self-test reproduces, plus one positive fixture with no findings.
- **SC-002**: The replay covers 100% of the RP-167 conflicted merges that touched a register file (117 for the JSON register, 91 for the markdown register), and its control arm reproduces at least 95% of those conflicts.
- **SC-003**: The spec document states, for the proposed layout, how many of the 117 and 91 merges would still conflict and how many clean merges the validator flags.
- **SC-004**: The reader list matches a fresh repository search with zero omissions.
- **SC-005**: The reference converter round-trips the current register with zero data differences and the source order kept.
- **SC-006**: The research self-check `python -I docs/lab/eng-support/tools/rp174_validate.py --self-test` exits 0, and `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is unaffected (no product files changed).

## Assumptions

- The audited revision is origin/main at the time of the run (b6f72f14ca), recorded in the spec document; the merge list is RP-167's (`docs/lab/eng-support/rp167-data.json`, revision fc24fa1b3e).
- Paths moved from docs/research/ to docs/lab/engineering/research/; the replay accepts both.
- The paper's own `docs/lab/paper/sources.json` is generated by `docs/lab/paper/tools/build_sources.py` and regenerated rather than hand-merged, so it is out of scope except as a contrast.
- Engineering implements the validator as a script under scripts/ with its own CTest; research only supplies the spec and prototype.
- The lead commits; this feature does not commit.
