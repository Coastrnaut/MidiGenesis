# Feature Specification: Glossary and jargon check for maintained docs and READMEs

**Feature Branch**: `round8/specs-s6` (spec folder `specs/1169-mg-1169-glossary-and-jargon-check-for-maintained-docs`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1169 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md, section F2; priority P2;
kind new; batch S6; no predecessors). Scope as drafted: "One plain glossary (X06, T6, EBR, gate, slot, token, ...);
maintained docs and remaining READMEs define every abbreviation on first use or link the glossary; each README opens with
'what this is / how to run it' without regex. 'Maintained docs' means engineering-owned docs only; research docs join
through RP-224; one shared glossary, owner: the lead." Acceptance as drafted: `docs.jargon_check`: every abbreviation (2+
capitals) in the maintained-doc list resolves to the glossary or a first-use definition; planted undefined term fails;
README first section has no regex. Owner basis (PM relay 2026-12-10 18:11 EST): the repository must be readable with
plain English and basic programming skills, with no regex knowledge needed. Related: the MG-1114 amendment (README fold)
keeps the opening section this feature defines; MG-1164 supplies the named test groups READMEs point to.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where do the glossary, the maintained-doc list and the allow-list live? → A: `docs/glossary.md` (public, one
  `## Term` heading per entry so readers and the check find entries by heading text), and the lists beside the check in
  `tests/docs/jargon/maintained-docs.txt` and `tests/docs/jargon/allowed-words.txt` (one entry per line, `#` comments).
- Q: What program runs `docs.jargon_check`? → A: a new `jargon` subcommand of the existing Qt-free C++ repository
  checker (`mg_repo_check jargon --root DIR`), registered in the docs suite with planted fixtures under
  `tests/docs/jargon/planted/` and a companion `docs.jargon_check_negative` test that expects the planted cases to fail;
  no Python is added.
- Q: How does the check recognise the README opening parts and a regex pattern? → A: The first section must contain a
  line starting `What this is:` and a line starting `How to run it:` (plain fixed labels). A regex pattern is any of
  these in that section: a test-runner option `-R` or `-E` followed by an argument, or an argument containing `^`, `$`
  at its end, `\.`, `.*` or `[...]` character classes; the check finds them with plain string steps.

## User Scenarios & Testing *(mandatory)*

The users are a new contributor or reviewer who knows English and basic programming but none of the project's history,
the engineering lead who owns the glossary and the doc list, and the docs test suite, which must keep the docs readable
after every change.

### User Story 1 - Look up any project term in one place (Priority: P1)

A reader meets an abbreviation or project word (X06, T6, EBR, gate, slot, token, MGL, ...) in a maintained doc or a
README. Either the doc defines it the first time it is used, or the reader finds it in the one shared glossary, which
gives a plain definition of at most 40 words and, where useful, a link to the doc that explains it in full.

**Why this priority**: Without the glossary every other rule has nothing to resolve against.

**Independent Test**: pick any abbreviation from the maintained-doc list; it is either defined on first use in that doc
or has a glossary entry.

**Acceptance Scenarios**:

1. **Given** the glossary and the maintained-doc list, **When** the check runs, **Then** every abbreviation (FR-005 rule) found in a listed doc resolves to a glossary entry or to a first-use definition in that doc,
   and the check passes.
2. **Given** a planted doc in the list that uses an abbreviation with no glossary entry and no first-use definition,
   **When** the check runs, **Then** it fails and names the doc, the line and the term.
3. **Given** a glossary entry, **When** a reader opens it, **Then** it has the term, a plain definition with no regex and
   no undefined abbreviation, and optionally one "see" link.

---

### User Story 2 - Every README opens with what it is and how to run it (Priority: P1)

Each remaining README (outside `specs/` and the research-owned part of `docs/lab/`) starts with a short opening section
that says, in plain words, what the folder is and how to run or use it, naming commands and named test groups rather
than patterns.

**Why this priority**: The README is the first thing a new reader opens; the owner's bar applies there first.

**Independent Test**: read the first section of each README in the list; it has both parts and no regex.

**Acceptance Scenarios**:

1. **Given** a README in the list, **When** the check runs, **Then** its first section (text before the second heading)
   contains a line starting `What this is:` and a line starting `How to run it:`, and contains no regular-expression
   pattern (as defined in FR-007).
2. **Given** a planted README whose first section tells the reader to select tests with a pattern, **When** the check
   runs, **Then** it fails and names the file and line.
3. **Given** a README folded into another doc by MG-1114, **When** the fold lands, **Then** the target keeps the opening
   section and the check still passes.

---

### User Story 3 - The lead keeps the doc list and glossary current (Priority: P2)

The lead owns one maintained-doc list (engineering-owned docs and READMEs) and the glossary. Adding a doc to the list,
or adding a term, is a one-line change. Research docs are added later through RP-224 without changing the rules.

**Why this priority**: Keeps the check cheap to maintain; not needed for the first passing run.

**Independent Test**: add one doc to the list; the check covers it on the next run with no other change.

**Acceptance Scenarios**:

1. **Given** a new doc added to the list, **When** the check runs, **Then** the new doc is checked under the same rules.
2. **Given** a listed path that does not exist, **When** the check runs, **Then** it fails and names the missing path
   (a stale list is an error, not a silent skip).
3. **Given** a glossary entry that no listed doc uses, **When** the check runs, **Then** it reports the entry as unused
   but does not fail.

### Edge Cases

- Words in capitals that are not abbreviations (headings in capitals, "README", "TODO", file names, code identifiers,
  test names, command names, hashes, ids such as MG-1169 or RP-224): text inside inline code or code blocks, link
  targets and ids of the form `XX-NNN` are not checked; a short fixed list of ordinary capitalised words is allowed.
- A term defined later in a doc than its first use: counts as undefined at the first use.
- Plural or possessive forms (`EBRs`, `EBR's`): resolve to the base term.
- Frozen or dated records (registration-list files, deviations, rulings, preregistration text, experiments records)
  are never on the list and never edited by this feature.
- Research-owned docs under `docs/lab/` (outside `docs/lab/engineering/`) are out of scope until RP-224 adds them.
- CLAUDE.md is not in the list (its wording changes need the owner's words).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST have exactly one shared glossary of project terms, `docs/glossary.md`, owned by the
  lead, with one `## Term` entry per term: the term, a plain definition of at most 40 words, and an optional link.
- **FR-002**: The glossary MUST cover at least X06, T6, EBR, gate, batch gate, slot, build token, test token, ledger,
  MGL, MCP, Spec Kit and every other abbreviation found by the check in the listed docs at delivery. "Round" is not a
  glossary entry: round wording leaves live files (MG-1184..1195), and the dated records that keep it are explained by
  `docs/lab/history-words/README.md`.
- **FR-003**: Glossary definitions MUST contain no regular-expression pattern and no abbreviation that is not itself in
  the glossary.
- **FR-004**: The repository MUST have one maintained-doc list (`tests/docs/jargon/maintained-docs.txt`) naming every engineering-owned doc and README the check
  covers; paths are plain repository paths, one per line, no wildcard patterns. The first list holds every tracked
  `README.md` outside `specs/` and `docs/lab/`, every `docs/*.md` and `docs/<folder>/*.md` outside `docs/lab/`, and the
  living (not dated) files of `docs/lab/engineering/` that the lead names; research docs join through RP-224.
  Implement-time refinement (lead decision, reversible): READMEs inside `planted/` test folders and the six READMEs whose
  bytes a sha256 manifest pins (frozen fixture records, FR-011) are not listed; the list file names them in a comment.
  READMEs inside folders whose names still carry history wording (27 at implement time) are not listed yet either:
  naming those paths would grow `governance.no_round_wording` (MG-1185 ratchet, values only go down). They already
  open with the two lines of FR-007, and the folder-rename features MG-1186..1195 add them to the list.
  The first named living engineering doc is `docs/lab/engineering/README.md`; the glossary itself is listed too.
- **FR-005**: The check `docs.jargon_check` MUST find every abbreviation in the prose of each listed doc and fail
  unless it is defined at its first use in that doc or has a glossary entry. An abbreviation is a word of two or more
  characters that starts with a capital letter and has no lower-case letter after a trailing plural `s` or possessive
  `'s` is removed (EBR, MGL, X06, T6). One with two or more capital letters (EBR, MGL, the "2+ capitals" of the ledger
  acceptance) must resolve; one with a single capital letter followed by digits (X06, T6, E32, F1) is a numbered label,
  treated like an id, and counts only when the glossary has an entry for it (implement-time refinement: the docs use
  many experiment, chore and handle labels such as E32 and C59 that are ids, not jargon). It is defined at first use when that first occurrence is written as
  `TERM (plain expansion)` or `plain expansion (TERM)`. Glossary lookup compares the base term with the `## Term`
  headings exactly (same capitals).
- **FR-006**: The check MUST skip inline code, code blocks, link targets, HTML comments, web addresses, file paths
  and dotted names (`PROTOCOL.md`), words with an underscore (code names), ids of the form letters-dash-digits, headings
  with no lower-case letter (all-caps headings), and the words in the short allow-list
  `tests/docs/jargon/allowed-words.txt`: ordinary capitalised words (README, TODO, OK), command-line placeholders
  (FILE, DIR), chord-degree roman numerals (II, VI) and the capitalised keywords of the MGL language (SECTION, TEMPO).
- **FR-007**: The check MUST fail when the first section (the text before the second heading line) of any listed README lacks a line starting `What this is:` or
  a line starting `How to run it:`, or contains a regular-expression pattern: a test-runner `-R`/`-E` option with an
  argument, or an argument containing `^`, a trailing `$`, `\.`, `.*` or a `[...]` character class.
- **FR-008**: The check MUST fail on a listed path that does not exist.
- **FR-009**: Every failure MUST name the file, the line and the term or rule, in plain words.
- **FR-010**: The check MUST include planted negative cases under `tests/docs/jargon/planted/` (an undefined
  abbreviation, a README opening with a pattern, a missing listed path), run by `docs.jargon_check_negative`, which
  passes only when each planted case fails with its named file and line; the check's own planted cases run as
  `docs.jargon_check_selftest` (`mg_repo_check jargon --self-test`).
- **FR-011**: The feature MUST NOT edit research-owned docs, CLAUDE.md, frozen or dated records, any file named in the
  registration list or any `*frozen.json`; it edits only engineering-owned docs and READMEs to add definitions,
  glossary links and opening sections.
- **FR-012**: The check MUST be readable with basic programming skills: its rules are plain string steps, with no
  regular expressions in the check itself.
- **FR-013**: The check (`mg_repo_check jargon`) MUST exit 0 with no findings, 1 with findings, and 2 on a bad option
  or an unreadable list, glossary or allow-list file.
- **FR-014**: A glossary entry that no listed doc uses MUST be reported as a note (`unused glossary entry: <Term>`)
  without failing.
- **FR-015**: The real-tree check MUST finish in under 10 seconds.

### Key Entities

- **Glossary entry**: term, plain definition (at most 40 words), optional "see" link.
- **Maintained-doc list**: ordered list of repository paths covered by the check; owner: the lead.
- **Allow-list**: ordinary capitalised words that are not abbreviations (for example README, TODO, OK).
- **Finding**: file, line, term or rule, plain message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of abbreviations in the listed docs resolve to the glossary or a first-use definition
  (`mg_repo_check jargon` reports 0 findings on the delivery commit).
- **SC-002**: 100% of listed READMEs open with "what this is / how to run it" and 0 regex patterns in their first
  section.
- **SC-003**: Each of the 3 planted negative cases makes the check fail with a message naming the planted file and line.
- **SC-004**: A reader with basic programming skills can answer "what does this folder do and how do I run it" from
  the first section of any listed README in under 2 minutes (checked by the MG-1094 beginner walkthrough, not by this
  feature's tests).

## Assumptions

- "Maintained docs" means engineering-owned docs: `docs/` outside `docs/lab/`, `docs/lab/engineering/` living docs that
  are not dated records, and READMEs outside `specs/` and research-owned folders. Research docs join through RP-224.
- The existing Studio UX glossary (`docs/lab/engineering/rounds/round3/ux/glossary.md`, MG-310) is a product-word
  design artifact and stays as is; the new glossary may link to it but does not replace it.
- The check runs in the existing docs suite (build-independent), so it runs in the Release suite like other `docs.*`
  checks.
- Engineering doc edits that the check requires land in the same feature; research docs and CLAUDE.md are untouched.
