# Feature Specification: Plain-English pass on research living docs (RP-224)

**Feature Directory**: `specs/rp-224-plain-english-pass-research`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-224 (P2; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"). Acceptance (verbatim): "Each target doc passes a written checklist (terms defined at first use, no regex, no
unexplained abbreviation); a non-writer reader review PASS per doc; numbers and claims unchanged (diff review)".
Predecessors: RP-223 (per doc); engineering MG-1169 (shared glossary with a named owner).

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "the repo needs to be easier to read and understand, it shouldnt expect an understanding of regex to
  understand, it should only require english and basic programming skills"

## Context

Research keeps 19 files after the document cut (RP-189 merge map, section 3): 11 topic files (T1..T11) and 8 records
(R1..R8). The records are frozen, registered or hash-pinned and are never reworded. The 11 topic files are the living
docs this feature makes plain. They are large (about 228,000 words in total; the manuscript, technical report,
assertion outline and source list are the biggest) and two other research features are changing them now (RP-223
consolidation waves and RP-235 wording). So the rewrite of each topic file happens only after that file's last RP-223
wave. What can be done now, as new files only, is the measuring stick: the written checklist, a per-doc baseline
measurement, a reader-review form, a glossary proposal for engineering's shared glossary (MG-1169) and a wave order.

**Terms used in this spec**

- **Target doc**: one of the 11 topic files T1..T11 named in the RP-189 merge map, section 3.
- **Plain-English checklist**: the written list of checks a target doc must pass (defined in this feature).
- **Abbreviation**: a short form written in capitals or as letters plus digits (for example "MGL", "RC1", "X06").
- **Defined at first use**: the first time a term or abbreviation appears in a doc, the same sentence or the one
  after it says what it means, or links to its glossary entry.
- **Regex**: a pattern in the regular-expression language (special characters such as a caret, a backslash-letter
  pair or a dot-star used as a pattern). Quoted text from a frozen record is not counted.
- **Non-writer reader review**: a read of a target doc by someone (a person or an agent) who did not write or edit it
  in this feature, using the reader-review form, ending in PASS or FAIL with reasons.
- **Diff review**: a side-by-side comparison of the doc before and after the rewrite that confirms every number and
  every claim is unchanged.
- **Baseline**: counts measured on each target doc before any rewrite (see FR-004).

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which docs are targets? → A: The 11 topic files T1..T11 of the RP-189 merge map; the 8 records R1..R8 and every
  file the map marks keep-protected or parked are out of scope.
- Q: When can a target doc be rewritten? → A: Only after its last RP-223 wave has landed and RP-235 has reworded it,
  so the rewrite never collides with those features; until then the rewrite tasks stay blocked with that blocker named.
- Q: Who owns the glossary? → A: Engineering's MG-1169 names the owner and the single file; research supplies a
  proposal of its own terms with definitions and does not create a second glossary.
- Q: What counts as a "short sentence"? → A: At most 30 words; a longer sentence is listed in the baseline and split in
  the rewrite unless it is a quote, a table cell or a reference entry.
- Q: How are quotes handled? → A: Verbatim owner words, frozen-record quotes and literature quotes keep their exact
  text; an explanation may follow them.
- Q: Who does the reader review? → A: An agent or person who did not edit that doc in this feature, using the form;
  a FAIL sends the doc back with the reasons.
- Q: What does "numbers and claims unchanged" mean in practice? → A: Every number in the old text appears in the new
  text with the same value and meaning, and every claim keeps its strength (no new "shows", no dropped limitation);
  the diff review lists each moved number.
- Q: How does the baseline recognise a regex-like item without asking the reader to know regex? → A: By a fixed list of
  marker character pairs described in words in the baseline file (for example a backslash followed by a letter, a dot
  followed by a star, a caret right after an opening bracket or quote); each hit is listed with its line so a person
  can check it by eye. Hits inside fenced code that quote a frozen record are counted separately.
- Q: Where does the glossary proposal go if MG-1169 has no owner yet? → A: It stays as a new file under
  `docs/lab/research-review-audit/rp-224/` and is handed to engineering through the research lead; nothing is added to
  any existing doc.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A written measuring stick for every target doc (Priority: P1)

A research writer about to rewrite a target doc has one checklist that says what "plain English" means here, and a
baseline that says where the doc fails today.

**Why this priority**: without the checklist and baseline no rewrite can be judged; both can be made now.

**Independent Test**: The checklist file exists with numbered checks a reader can apply without regex knowledge, and
the baseline file has one row per target doc with its counts.

**Acceptance Scenarios**:

1. **Given** the checklist, **When** a reader applies it to any target doc, **Then** each check gives yes or no without
   needing a tool beyond reading and counting.
2. **Given** the baseline, **When** it is read, **Then** it has 11 rows (T1..T11) each with word count, long-sentence
   count, regex-like item count and abbreviation count, at a named commit.

---

### User Story 2 - Reader review and diff review forms (Priority: P2)

A reviewer who did not write the doc can say PASS or FAIL with reasons, and a second check confirms numbers and claims
are unchanged.

**Why this priority**: the acceptance needs a non-writer PASS and a diff review per doc.

**Independent Test**: The reader-review form and the diff-review form exist and each ends with a PASS/FAIL line and a
reasons field.

**Acceptance Scenarios**:

1. **Given** a rewritten doc, **When** the reviewer fills the form, **Then** the result is PASS or FAIL with the failed
   checklist items listed.
2. **Given** a before and after version, **When** the diff review runs, **Then** every number in the old text is found
   in the new text with the same meaning, or the review fails.

---

### User Story 3 - Glossary proposal and wave order (Priority: P3)

Engineering's shared glossary (MG-1169) receives research's terms with plain definitions, and the rewrite has an order
that follows the RP-223 waves.

**Why this priority**: the glossary is owned by engineering; research can supply input now; the order avoids
collisions.

**Independent Test**: The glossary proposal lists each research term with a one-sentence definition and the target docs
that use it; the wave order lists the 11 docs with their blocker.

**Acceptance Scenarios**:

1. **Given** the proposal, **Then** every term has a definition of one or two sentences in plain English.
2. **Given** the wave order, **Then** every target doc has its predecessor (its RP-223 wave and RP-235) named.

### Edge Cases

- A target doc is merged away or renamed by RP-223 or RP-234: the baseline row keeps the old name and the wave order
  points to the new one.
- A doc quotes a regex from a frozen record: the quote stays, with a plain-English explanation next to it.
- A term has two meanings in different docs: the glossary proposal lists both and flags it for MG-1169.
- A reviewer FAIL after rewrite: the doc goes back to the writer; a second review is by a different reviewer if
  available.
- A number appears only in a table that is reformatted: the diff review still matches it by value and row label.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The feature MUST define the 11 target docs by path and exclude the 8 records and every protected or
  parked file.
- **FR-002**: The plain-English checklist MUST contain at least these checks: terms defined at first use; no regex
  outside quoted frozen text; no unexplained abbreviation; sentences of at most 30 words outside quotes, tables and
  references; one idea per paragraph; commands written as named commands rather than patterns; numbers and claims
  unchanged.
- **FR-003**: Each check MUST be answerable yes or no by reading, with no regex knowledge needed.
- **FR-004**: The baseline MUST give, per target doc at a named commit: words, lines, sentences over 30 words,
  regex-like items, distinct abbreviations and abbreviations used before any definition.
- **FR-005**: The reader-review form MUST end in PASS or FAIL, list failed checks and name the reviewer and the doc's
  commit.
- **FR-006**: The diff-review form MUST list every number in the old text and where it appears in the new text, and
  every claim whose wording changed with a note that its strength is unchanged.
- **FR-007**: Research MUST NOT create a second glossary; the glossary proposal is input to MG-1169 only.
- **FR-008**: The rewrite of a target doc MUST wait for its last RP-223 wave and for RP-235; until then its tasks are
  marked blocked with that blocker.
- **FR-009**: Verbatim owner words, frozen-record quotes and literature quotes MUST keep their exact text.
- **FR-010**: This feature MUST NOT edit any existing file before its blockers clear; now it writes only new files in
  its spec folder and under `docs/lab/research-review-audit/rp-224/`.
- **FR-011**: Everything this feature writes MUST itself pass the plain-English checklist.

### Key Entities

- **Target doc**: id (T1..T11), path, owner, blocker.
- **Baseline row**: target id, commit, words, lines, long sentences, regex-like items, abbreviations, undefined
  abbreviations.
- **Review record**: doc, commit, reviewer, result, failed checks, reasons.
- **Glossary term**: term, definition, docs using it, notes.

## Success Criteria *(mandatory)*

- **SC-001**: 11 of 11 target docs have a baseline row at a named commit.
- **SC-002**: The checklist has at least 7 checks, each answerable yes or no by reading.
- **SC-003**: After rewrite (blocked now): 11 of 11 target docs pass the checklist, have a non-writer PASS and a diff
  review with 0 changed numbers or claims.
- **SC-004**: 0 existing files edited by this feature before its blockers clear.
- **SC-005**: 0 regex patterns in anything this feature writes.

## Assumptions

- The RP-189 merge map (walk commit 23c675bff) is the source of the target list; if RP-223 changes it, the wave order is
  updated.
- Counting for the baseline uses a throwaway read-only script in a scratch folder; the method is described in words so
  anyone can repeat it; no script is committed.
- No build, binary, token, ctest or money is used.
- The parked documentation system (Sphinx, MyST, the manual; owner 2026-12-10 18:10 EST) is not used: the docs stay
  plain Markdown.
- MG-1169 has no spec yet; research's proposal waits for it.
