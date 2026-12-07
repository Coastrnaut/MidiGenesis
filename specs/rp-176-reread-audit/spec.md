# Feature Specification: Full re-read audit of every counted evidence link (RP-176)

**Feature Branch**: `research/paper` (feature directory `specs/rp-176-reread-audit`)

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "RP-176 full re-read audit of every counted evidence link. One reader per claim C01..C20
re-opens every counted link's cached PDF (373 links; sha256 re-verified against sources.json), checks identity,
locator, every number/quote in finding, entailment, directness, music_domain and each manuscript sentence citing the
work; per-link verdict ok/minor/major with exact fix text; readers write only docs/lab/paper/archive/reread-audit/reread-CXX.json;
lead applies fixes in lit/*.json or manuscript with wording_log entries; major defects that change a counted verdict
get review-round14-CXX.json; register regenerated with integrate.py and build_sources.py --offline; summary
docs/lab/paper/archive/reread-audit/reread-summary.md; each reader records up to 3 engineering opportunities for RP-177."

## Clarifications

### Session 2026-12-04

Answered by the agent with documented defaults (no owner gate; research output only).

- Q: Which numbers and quotations must the reader check for each link? → A: every digit-bearing value (counts,
  percentages, scores, p-values, sample sizes, ranges) and every quoted span in the finding and the entailment are
  checked one by one; numbers in limitations and counterevidence are checked too, and a defect there is major only
  when the same number appears in a manuscript sentence, otherwise minor. Years, table, section and page labels are
  part of identity or locator, not numbers to check.
- Q: When is a number that differs from the source minor rather than major? → A: a value equal to the source after
  rounding to the precision written in the finding is ok; a unit or scale slip that leaves the value recoverable
  from one table (0.78 written as 78) is minor; any other difference is major.
- Q: Which parts of the manuscript count as citing sentences? → A: the whole manuscript file, including tables,
  captions, footnotes and appendices; the reference list entry of the work is checked for identity (author names,
  year, title, venue) and a reference list error is minor.
- Q: Who writes the round-14 review entries and how? → A: one independent reviewer agent per affected claim, chosen
  so that it did not read that claim in the audit, re-reads the cached full text of each affected link and writes
  `review-round14-CXX.json` in the existing review format (identity, locator_checked, finding_accurate, verdict,
  directness, notes) against the corrected link text; its verdict is final for counting.
- Q: What happens when a link record or manuscript line changes between the pin and the lead's fix application? → A:
  readers audit the pinned text; before applying a fix the lead compares the current text with the pinned text, and
  when they differ it re-judges the fix against the current text and records the outcome (applied, adapted or
  obsolete) in the summary.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lead knows every counted link was re-read against its source (Priority: P1)

The research lead opens one audit file per claim (C01..C20) and finds every counted evidence link of that claim, each
re-read from its hash-verified cached full text, with the checks made (identity, locator, every number or quotation in
the finding, entailment, directness, music domain) and one verdict: ok, minor or major. Together the 20 files cover
all 373 counted links exactly once.

**Why this priority**: the paper's argument rests on the counted links; a wrong number, wrong locator or a finding
that does not entail the reason weakens the whole claim, and earlier rounds reviewed links in batches, not every link
against its full text in one pass.

**Independent Test**: run the audit coverage check; it reports 373 of 373 counted links covered by exactly one link
record, 20 of 20 claim files present and valid against the audit file contract, and every recorded sha256 equal to
the one in the source register.

**Acceptance Scenarios**:

1. **Given** the evidence register with 373 counted links over C01..C20, **When** the 20 audit files are checked,
   **Then** every counted (reason, work_key) pair appears exactly once and no non-counted link appears as audited.
2. **Given** a counted link, **When** its audit record is read, **Then** it names the cached file, the expected and
   the recomputed sha256 (equal), the identity result, the locator result, each number or quotation of the finding
   with where it was found (page) or "not found", the entailment, directness and music-domain results, and one
   verdict from ok, minor, major.
3. **Given** a link whose verdict is minor or major, **When** its record is read, **Then** every defect states the
   field it concerns, the current text, the problem and the exact replacement text (or exact action) that fixes it.

---

### User Story 2 - Every manuscript sentence citing a counted work is checked (Priority: P1)

For each counted link the reader finds every manuscript sentence that cites the work (author-year citation) and judges
whether the sentence says only what the source supports; each sentence gets ok, minor or major with exact
replacement text for non-ok sentences.

**Why this priority**: readers of the paper see the manuscript sentences, not the link records; an accurate link record
behind an overstated sentence is still a defect in the paper.

**Independent Test**: the coverage check lists, for each audited work, the manuscript lines that match its citation
(first-author surname folded to ASCII plus year); every such line appears in the link's manuscript checks with a
verdict, or is recorded there as a false match.

**Acceptance Scenarios**:

1. **Given** a counted work cited in the manuscript, **When** its audit record is read, **Then** each citing
   sentence's line number, verdict and (for non-ok) exact replacement text are present.
2. **Given** a counted work the manuscript does not cite, **When** its audit record is read, **Then** the manuscript
   check list is empty and the record says the work is not cited in the manuscript.

---

### User Story 3 - Defects are fixed and the register stays consistent (Priority: P1)

The lead applies every major fix and every minor fix (or declines a minor fix with a stated reason) in the link
records or the manuscript, logs each change in the claim's wording log, adds an independent round-14 review entry for
every major defect that changes whether a link counts, regenerates the evidence register and the source register, and
publishes one summary with counts per claim and verdict and every manuscript change.

**Why this priority**: the audit only helps the paper if its findings land; the counting rule must keep deciding what
counts, so a change in whether a link counts must come from a review entry, never from an edit to the count.

**Independent Test**: after the fixes, the summary lists every non-ok link with the applied or declined fix, the
register regenerates without error, the counted-link total in the summary equals the regenerated register's total,
and every counted link is still hash-verified.

**Acceptance Scenarios**:

1. **Given** a major defect that changes a counted verdict (wrong work, finding not in the source, entailment does not
   follow), **When** the fix is applied, **Then** an independent reviewer (not the reader of that claim) writes a
   round-14 review entry for that link, and the regenerated register reflects the reviewed verdict.
2. **Given** any applied fix, **When** the claim record is read, **Then** its wording log has one entry naming the
   link, the old text, the new text and the audit file that motivated it.
3. **Given** the regenerated registers, **When** the summary is read, **Then** it states counts per claim and per
   verdict, the counted total before and after, and every manuscript change with old and new text.

---

### User Story 4 - Engineering opportunities are captured while reading (Priority: P3)

While reading, each reader notes up to 3 engineering opportunities the sources suggest for the product, each backed by
a work and a locator, so the engineering-directions survey (RP-177) starts from read evidence.

**Why this priority**: useful by-product; the audit is complete without it.

**Independent Test**: each audit file holds 0 to 3 opportunity entries, each with at least one work key and locator.

**Acceptance Scenarios**:

1. **Given** an audit file, **When** its opportunities are read, **Then** there are at most 3, each naming a title,
   the source work key and locator, the gap observed and the proposal.

### Edge Cases

- A cached file whose recomputed sha256 differs from the register: the link is not read from that file and the reader
  records it with a major full-text defect; the lead re-fetches an open-access copy of the same version, records the
  new digest in the manifest entry (with a note in the pin metadata listing re-fetched works) and asks the reader to
  re-audit that link against the new digest, which replaces the defect record; if no copy is available the major
  defect stands (no verifiable full text) and goes to a round-14 review.
- A cached file whose text cannot be extracted (scanned image): the reader reads the page images; if still unreadable
  the link is recorded major with the fix "re-review from a readable copy" and the lead resolves it as for a hash
  failure.
- A work counted under more than one reason or claim: each (reason, work_key) pair is audited by the reader of its
  claim; manuscript sentences citing that work are checked by each such reader, and the lead merges duplicate
  manuscript fixes (the stricter fix wins; conflicts are listed in the summary).
- A locator naming printed page numbers that differ from PDF page numbers: the locator is ok when either numbering
  resolves to the cited content and the record says which; a locator that resolves only after a one-page shift is
  minor.
- A finding number that is a correct derivation (sum, difference, rounding) of numbers in the source: ok when the
  derivation is stated or obvious from one table; otherwise minor with the derivation added.
- Several authors share a surname and year in the manuscript: the reader disambiguates by the reference list entry;
  an ambiguous citation is a minor defect with a fix that adds a disambiguating letter or title word.
- A manuscript sentence citing several works: each reader judges only the part attributed to its work; the sentence
  verdict is the worst verdict across readers.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The audit MUST cover every link with `counted` true in `docs/lab/paper/evidence-register.json` at the
  audit pin (373 links over C01..C20 at the time of writing), each exactly once, and no other link.
- **FR-002**: The lead MUST build, before any reader starts, one audit manifest listing per claim every counted link
  with reason, work key, title, authors, year, cached file path, expected sha256 and the hash result, and MUST record
  the pin (research-paper commit and evidence-register sha256) it was built from. Each entry also records whether the
  cached file exists. Readers take locator, finding,
  entailment, directness, music domain and the other link fields from the claim's link record at the pin.
- **FR-003**: Each reader MUST recompute the sha256 of every cached file it reads and MUST NOT read a file whose
  digest differs from the manifest; a mismatch is reported to the lead as described in Edge Cases.
- **FR-004**: For each link the reader MUST check: identity (title, authors, year and venue of the cached file against
  the record), locator (the cited section, table, figure or page exists and holds the cited content), every number and
  every quotation in the finding and the entailment (each found or not found, with page; numbers in limitations and
  counterevidence also, per Clarifications), entailment (the finding supports the stated
  entailment and the reason it is counted under), directness (direct or indirect as recorded) and music domain (true
  only when the source's material or task is music).
- **FR-005**: Each link MUST receive exactly one verdict: ok (no defect), minor (wording, a unit or scale slip whose
  value is recoverable from one table, a reference-list error, a locator off by one page or
  section, a missing qualifier that changes no number or conclusion, a directness or music-domain label error that
  does not affect counting) or major (a number that differs from the source beyond the rounding written in the finding, a quotation not in the source, a claim the source does not make,
  an entailment that does not follow, wrong work or version, no verifiable full text). The verdict is the worst
  severity among its defects.
- **FR-006**: Every minor or major defect MUST carry the affected field, the current text, the problem and an exact
  fix: the full replacement text for a text field, or one named action (uncount via review, replace locator, re-fetch)
  for a non-text defect.
- **FR-007**: Each major defect MUST state whether, if the fix is applied, the link would still meet the counting rule
  (identity ok, locator checked, finding accurate, verdict supports); a defect for which it would not MUST be marked
  as changing the counted verdict.
- **FR-008**: For each link the reader MUST list every manuscript sentence citing the work anywhere in the manuscript
  file, including tables, captions, footnotes and appendices (at least every line the coverage check matches, plus any
  further citation the reader finds; a matched line that cites a different work is recorded as a false match), and check the work's reference list entry, with a verdict ok, minor or major and, for non-ok, the exact replacement
  sentence.
- **FR-009**: Readers MUST write only their own claim's audit file under `docs/lab/paper/archive/reread-audit/` and MUST NOT edit link
  records, review files, the manuscript, the registers or any other file.
- **FR-010**: The lead MUST apply every major fix and every minor fix, or decline a minor fix with a reason recorded
  in the summary, in `docs/lab/paper/evidence/literature/CXX.json` or `docs/lab/paper/manuscript.md`, with one wording-log entry per
  applied change naming the link, old text, new text and the audit file; when the current text differs from the
  pinned text the lead re-judges the fix and records it as applied, adapted or obsolete.
- **FR-011**: For every defect marked as changing the counted verdict, an independent reviewer (one agent per affected
  claim that did not read that claim in the audit and re-reads the cached full text) MUST write a round-14 review
  entry for that link in `docs/lab/paper/evidence/literature/review-round14-CXX.json` in the existing review format, and that entry, not a manual edit, MUST decide whether the link counts. When the
  reviewer rejects a reader's fix, the lead reverts that fix to the reviewed text with a wording-log entry and the
  summary records the disagreement; the defect then counts as resolved by review (SC-003).
- **FR-012**: After all fixes the lead MUST regenerate the evidence register and the source register offline from the
  cached full texts, and every counted link MUST remain hash-verified.
- **FR-013**: The lead MUST write `docs/lab/paper/archive/reread-audit/reread-summary.md` with: the pin, link counts per claim and per
  verdict, hash failures and their resolution, counted totals before and after, every applied, adapted, obsolete and declined fix, every
  manuscript change with old and new text, and the round-14 review outcomes.
- **FR-014**: Each audit file MAY list up to 3 engineering opportunities, each with a title, at least one source work
  key with locator, the gap observed and the proposal; these feed RP-177 and change nothing in RP-176.
- **FR-015**: The audit MUST use the cached files only: no new downloads except an open-access re-fetch of a file
  whose hash fails, no provider calls, no spending, and no scholarly-index queries.
- **FR-016**: A coverage check MUST validate every audit file against the audit file contract and report coverage
  (counted links covered, missing, duplicated, extra) and verdict counts; the summary counts MUST come from it.
- **FR-017**: Audit records MUST quote source text only as needed to locate a check (at most 25 words per quotation)
  and MUST NOT reproduce tables, figures or passages of the sources.

### Key Entities

- **Audit manifest**: the pin (commit, register sha256, date) and per claim the list of counted links with the fields
  of FR-002 (`docs/lab/paper/archive/reread-audit/manifest.json`).
- **Claim audit file** (`reread-CXX.json`): claim id, reader, date, manifest pin, link audit records, totals,
  engineering opportunities.
- **Link audit record**: reason, work key, cached file, expected and recomputed sha256, the checks of FR-004, manuscript
  checks, defects, verdict, whether the counted verdict changes.
- **Defect**: field, severity, current text, problem, exact fix, changes-counted flag.
- **Manuscript check**: line, sentence, verdict, note, replacement sentence.
- **Engineering opportunity**: title, source work keys with locators, gap, proposal.
- **Round-14 review entry**: an entry of the existing review format for one link, written by an independent reviewer.
- **Audit summary**: the report of FR-013.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 373 of 373 counted links (or the pin's count, if it differs) are covered by exactly one link audit
  record across 20 of 20 claim files; 0 missing, 0 duplicated, 0 extra.
- **SC-002**: 100% of link audit records carry a recomputed sha256 equal to the manifest's, or a hash-failure
  resolution listed in the summary.
- **SC-003**: 100% of minor and major defects carry an exact fix; 100% of major fixes are applied; 100% of minor
  fixes are applied or declined with a reason.
- **SC-004**: 100% of defects marked as changing the counted verdict have a round-14 review entry by an independent
  reviewer.
- **SC-005**: after regeneration, the counted total in the summary equals the register's counted total and every
  counted link is hash-verified.
- **SC-006**: 100% of manuscript lines the coverage check matches to a counted work appear in that work's manuscript
  checks with a verdict or as a recorded false match.
- **SC-007**: 0 unticked checklist items in `specs/rp-176-reread-audit/checklists/`.

## Assumptions

- The audit pin is the evidence register at the research-paper commit on which the manifest is built (09c1e468 or
  later); links counted after the pin are out of scope and noted in the summary.
- Cache roots are `C:/GIT/MidiGenesis/docs/lab/pdf` and the worktree's `out/paper-cache`, as recorded in
  `sources.json`; all 373 counted links are hash-verified at the time of writing.
- Manuscript citations use author-year form ("Surname Year", "Surname and Surname Year", "Surname et al. Year"); the
  coverage check matches them by first-author surname folded to ASCII plus year, with the reference list used to
  disambiguate.
- Earlier independent review entries stay in force for links whose counted verdict does not change; a text fix that
  keeps the link counted needs a wording-log entry, not a new review.
- Readers are agents working in parallel, one per claim; the lead serialises all edits to link records, the
  manuscript and the registers.
- The paper's pin decision (paper stays on its pinned product commit) is unaffected: this audit changes evidence
  records and manuscript wording, not product results.
