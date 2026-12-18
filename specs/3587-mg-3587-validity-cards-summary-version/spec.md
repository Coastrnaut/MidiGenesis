# Feature Specification: New validity cards and summary version, held by a read-only check

**Feature Branch**: `feat/mg-3587-validity-cards-version`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3587 (research ruling 255; owner decision 89, 2026-12-14 10:13 EST, "yes approve all three as recommended"). The new version landed in fix round 1 (2f8f8241e). Ledger acceptance: the committed index equals the rendering with the card-results files that the validity fold index lists.

## Background

Round 6's validity fold has a new version. E41 is now folded from `results/E-41/pairs.json` into the card-results file `results/validity/E-41.json`. The fold index `results/validity/index.json` lists that file with its digest. The metric cards (`tests/resources/generated/engineering/rounds/round6/metric-cards/`) and `validity-summary.md` are rendered from it: untested 771, failing 8, standing "exploratory RC1 result". E43 and E44 are not run. The previous version (untested 1488) is kept as `results/validity/previous-untested-1488/` (index.json and version.json). No live test holds these facts together, so a later edit could change a card, drop a listed file, add an unlisted one, or alter the kept version unnoticed.

## Clarifications

### Session 2026-12-18

Autonomous run: recommended defaults taken and recorded.

- Q: How is hold 3 read, given that the summary has no separate version string and its counts appear verbatim in no card? → A: The lead's default of 2026-12-18, passed to research: rows are matched as metric, field and verdict strings in the cited card-results file, and the version string is the summary's "failing N" and "untested N" against `version.json`'s `superseded_by`.
- Q: How does a summary row's field name map to the card-results file? → A: "relation X" means `metrics[metric].relations["X"]`; any other field name means the key of that name on the metric's entry. The verdict is compared as text.
- Q: What happens in a build without the studio program (the GUI-free core build)? → A: The two tests are registered only when the studio program is built. Where they are registered, a missing renderer fails the check and is never skipped.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The cards are the rendering of the listed files (Priority: P1)

Research needs the committed metric-card pages to be exactly what the shipped renderer writes from the card-results files the fold index lists, with nothing recomputed.

**Independent Test**: render the cards from the listed files into a work folder and compare.

**Acceptance Scenarios**:

1. **Given** the committed repository, **When** the check renders the cards with exactly the files the fold index lists, **Then** the rendered `index.md` and every rendered page equal the committed ones as LF text, and no committed page is missing from the rendering or extra.
2. **Given** a planted copy with one hand-edited card number, **When** the check runs, **Then** it fails naming hold 0 (`cards`).

---

### User Story 2 - The fold index lists exactly the cards on disk (Priority: P1)

Research needs every listed card-results file present with its listed digest, and no unlisted card-results file in the folder.

**Independent Test**: compare the folder's card-results files with the index's `files` list.

**Acceptance Scenarios**:

1. **Given** the committed folder, **When** the check runs, **Then** each listed file (E-41.json today) exists and its LF-content sha256 equals the index's `sha256`.
2. **Given** a planted unlisted card-results file in `results/validity/`, a missing listed file, or a changed digest, **When** the check runs, **Then** it fails naming hold 1 (`index_files`).

---

### User Story 3 - The previous version stays as kept (Priority: P2)

A reader reproducing the earlier version needs `previous-untested-1488/` unchanged.

**Acceptance Scenarios**:

1. **Given** the committed folder, **When** the check runs, **Then** `previous-untested-1488/index.json` and `version.json` equal, as LF text, their content at 2f8f8241e.
2. **Given** a planted edit to either file, **When** the check runs, **Then** it fails naming hold 2 (`previous_version`).

---

### User Story 4 - The summary says only what the cards say (Priority: P2)

Research needs each line of `validity-summary.md` traceable to the card it cites, by string comparison only.

**Acceptance Scenarios**:

1. **Given** the summary, **When** the check reads every row of its failing, undetermined and redundancy tables, **Then** the row's metric, field and verdict (for a redundancy row, its metrics) appear in the card-results file it cites, and the row's source result equals the index's `source_result` for that file.
2. **Given** the summary, **When** the check runs, **Then** the E41 row's standing equals the index's E41 `standing`, and the summary's version string (its "failing N" and "untested N") equals the "untested N, failing N" recorded for the new version in `previous-untested-1488/version.json` (`superseded_by`).
3. **Given** a planted summary with a changed verdict, citation or count, **When** the check runs, **Then** it fails naming hold 3 (`summary`).

### Edge Cases

- Windows checkouts write CRLF; digests and comparisons use LF content (the folder is `text eol=lf`).
- A clone without 2f8f8241e fails with "history missing" (CI clones full history).
- `index.json` and the `previous-untested-1488/` folder are not card-results files.
- The empty tables (undetermined, redundancy) have one row of dashes; it cites nothing and is skipped.
- The renderer is a GUI-toolkit program; it runs with the offscreen platform. The tests are registered only where it is built, and a missing renderer fails the check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (hold 0)**: The check MUST fail unless the metric cards rendered by `midigenesis_ws studio metrics card --all --results <files>` from exactly the files the fold index lists equal the committed `metric-cards/` pages (`index.md` and every page) as LF text, with no page missing or extra. No number is recomputed by the check.
- **FR-002 (hold 1)**: The check MUST fail unless every file the fold index lists exists with an LF-content sha256 equal to the listed one, and no other card-results file (`*.json` other than `index.json` at the top of `results/validity/`) exists.
- **FR-003 (hold 2)**: The check MUST fail unless `previous-untested-1488/index.json` and `version.json` equal their content at 2f8f8241e as LF text; a clone without that commit fails with "history missing".
- **FR-004 (hold 3)**: The check MUST fail unless, by string comparison only: every non-empty row of the summary's failing and undetermined tables names a metric, field and verdict present in the card-results file it cites ("relation X" read as the metric's `relations["X"]`, any other field as the metric's key of that name); every non-empty row of the redundancy table names metrics that each have an entry with a `redundancy` key in the cited file; each such row has a source result equal to the index's `source_result` for that file; the summary's E41 standing equals the index's; and the summary's "failing N" and "untested N" equal the "untested N, failing N" in `version.json`'s `superseded_by`.
- **FR-005**: The check MUST NOT change any file in the repository; its renderings and planted copies go to a work folder in the build tree.
- **FR-006**: A planted mode MUST plant at least one fault per hold (a changed card page, an unlisted card-results file, a missing listed file, an edited kept version file, a changed summary verdict, a changed summary count) and each MUST make the check fail naming its hold.

### Key Entities

- **Fold index**: `results/validity/index.json` (`mg.r6.validity_index/1`): entries, listed files with digests and source results.
- **Card-results file**: a listed `results/validity/E-NN.json`.
- **Metric cards**: the rendered pages and `index.md` under `metric-cards/`.
- **Summary**: `validity-summary.md`.
- **Kept version**: `previous-untested-1488/index.json` and `version.json`.

## Success Criteria *(mandatory)*

- **SC-001**: On the committed repository the check passes with 0 repository bytes changed.
- **SC-002**: Every planted fault (at least 6, covering all 4 holds) fails with its hold named.
- **SC-003**: The rendering compares all 134 committed metric-card files (133 pages and the index) with 0 differences.

## Assumptions

- Hold 3's reading (rows as metric, field and verdict strings in the cited file; the version string as the failing and untested counts against `version.json`) is the lead's default of 2026-12-18, passed to research; research may refine it in an amendment.
- The renderer used is the one built with the check; the check is a product evidence test judged by its exit code.
- The fold index's digests are of the committed LF bytes (the folder is `text eol=lf` in `.gitattributes`).
