# Feature Specification: Critique statement splitter with a recall test on real stored text

**Feature Branch**: `feat/mg-721-741-stats-critique`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-723 (R6-158) Critique statement splitter with a recall test on real stored text.
Theme T27 (critique and explanation faithfulness); informs paper reasons C04-R3, C06-R4, C05-R1 (moves no claim
reason). Critique text is cut into checkable statements by fixed rules, and the cut is measured on real stored prose
as well as on templates. Construct stated narrowly: support of critique statements by measured facts, not
faithfulness to model internals (Jacovi and Goldberg 2020, doi:10.18653/v1/2020.acl-main.386) and not musical
judgement; atomic-statement decomposition as in FActScore (Min et al. 2023, doi:10.18653/v1/2023.emnlp-main.741).
Failure that must be detectable: a statement of the frozen set is lost or merged, or the real-text recall is not
reported. Tests: core.r6_critique_splitter, core.r6_critique_splitter_real_recall."

## Clarifications

### Session 2026-12-06

- Q: Is statement splitting done by a language model? → A: No; deterministic rules only, so the splitter is not itself an unsound judge.
- Q: Which language does the splitter handle? → A: English critique text; other languages are reported as not checkable (reason `language`).
- Q: Where do the real-text references come from? → A: Derived by a script from the fact ids each stored critique cites; split statements without a fact id are counted as `no reference` and reported, never labelled by hand.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; a mock arm would be a pipeline check only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Critique text becomes atomic, checkable statements (Priority: P1)

An experiment runner (E48) or an agent checking a critique wants each critique text cut into atomic statements, each
with the parts a fact matcher needs: the number it states and the precision that number's written form implies, the
metric it names (registry id or a known alias), where it points (bar or bar span, section, track, note id) and the
direction it claims (too high or too low, rises or falls). Taste, advice and listening claims are kept as statements
but marked not checkable. The splitter decides nothing about support (that is MG-741).

**Why this priority**: every later check of critique faithfulness (MG-741 matcher, E48) consumes these statements; a
lost or merged statement silently removes a claim from checking.

**Independent Test**: `core.r6_critique_splitter` loads the frozen MG-701 validation set through its manifest, splits
each statement's text and compares the result with the parts the set records.

**Acceptance Scenarios**:

1. **Given** the 600 statements of the frozen validation set, **When** each text is split, **Then** each yields
   exactly one statement whose number and precision, registry metric (or none for an invented name), section and
   direction equal the recorded stated parts, and every taste-or-advice statement is marked not checkable.
2. **Given** all statements of one song joined into one paragraph in set order, **When** the paragraph is split,
   **Then** the statement count equals the number joined (none lost, none merged) and their order is kept.
3. **Given** the same input twice, **When** the splitter runs, **Then** the outputs are byte-identical.
4. **Given** a validation set whose manifest hash does not match a listed file, **When** the test loads it, **Then**
   it refuses and names the file, and no statement is scored.

---

### User Story 2 - Recall on real stored critiques is reported with its n (Priority: P1)

The paper must not rest only on clean template sentences. The splitter's recall is measured on the real stored
critiques of the MG-672 stored subset (MG-642 stage S5a findings and S5b changes, which cite guard facts F1..F8),
against references derived mechanically from the fact ids those texts cite: each cited fact is one reference
statement with its metric and value. Recall (references matched by a split statement naming that metric or value)
is written with its n, and the small n is stated, never padded.

**Why this priority**: template recall alone would overstate how well the splitter handles free model prose.

**Independent Test**: `core.r6_critique_splitter_real_recall` reads the stored items through the stored-subset
manifest (both hashes checked), splits them, derives the references from the cited fact ids and writes
`tests/r6/critique/splitter/real-text-recall.json`.

**Acceptance Scenarios**:

1. **Given** the six stored items with their cited fact ids, **When** the test runs, **Then** the report states n
   items, n references, n matched, recall, the model and date label of each source, and the count of split
   statements that cite no fact id (`no reference`).
2. **Given** the recorded sources are absent (recorded evidence is local only and not in git), **When** the test
   runs, **Then** it prints a skip line naming the missing sources and passes as skipped, never as a measured recall.
3. **Given** a stored item whose hash differs from the manifest, **When** the test runs, **Then** it fails naming
   the item.

### Edge Cases

- Empty text or whitespace only: zero statements.
- Abbreviations and decimals ("e.g.", "0.62", "bars 5-12", "main-13") never end a statement.
- A sentence with two clauses joined by "and" that make two numeric claims becomes two statements; a clause without
  its own claim stays with its sentence.
- Percent numbers ("71.9%") are stated as fractions (0.719) with precision from the written decimals (0.0005).
- Hedges ("it looks like", "roughly") are recorded as a hedge flag and do not change the number.
- Non-English text (more than 30% of its letters outside ASCII) is one statement marked not checkable with reason
  `language`.
- A metric phrase that is neither a registry id nor a known alias is recorded as an unrecognised metric phrase, not
  matched to any metric.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The splitter MUST be deterministic and rule based (no model call, no randomness, no network, no Qt) and
  live in the Qt-free core.
- **FR-002**: It MUST cut text into sentences and sentence clauses, keeping decimals, ranges, abbreviations, ids and
  song names intact, and MUST split a clause list joined by "and", ";" or "," only when each part carries its own
  number, metric or direction.
- **FR-003**: For each statement it MUST record: the text and its character span; the stated number (fractions for
  percents) and the precision half a unit of its last written decimal; the metric as a registry id when the text uses
  an id or a known alias, else the unrecognised phrase; the locator (bar or bar span, section name or ordinal, track,
  note id); the direction (`above` for too high or above a median, `below` for too low or below it, `rises`,
  `falls`); hedge flag; cited fact ids (F1..Fn) when present; and
  `checkable` true or false with a reason (`taste`, `advice`, `listening`, `language`, `no_claim`).
- **FR-004**: Taste, advice and listening statements MUST be kept and marked not checkable; they are never dropped.
- **FR-005**: The splitter MUST NOT label support; it emits parts only.
- **FR-006**: The aliases come from the registry ids and the alias table of the frozen template list (read through
  the validation-set manifest by the test, embedded as a frozen copy in the splitter with a test that the two agree).
- **FR-007**: `core.r6_critique_splitter` MUST read the MG-701 set only through its manifest (hashes checked,
  refusal names the file), score every statement's parts and the per-song joined paragraphs, and check
  byte-identical output across two runs.
- **FR-008**: `core.r6_critique_splitter_real_recall` MUST read the MG-672 stored items through their manifest
  (source and item hashes), derive references from the cited fact ids only (never hand labels), compute recall with
  its n and write the report to the output path ctest passes (build tree); only an explicit `--write` run updates the
  committed `tests/r6/critique/splitter/real-text-recall.json`; with the recorded sources absent it MUST print
  `skip: recorded critique sources not available (...)` naming them and its OK line, and write nothing.
- **FR-009**: Offline only, zero outbound connections, 0 USD; recorded data carry their model and date label.
- **FR-010**: The recall report and the test logs MUST NOT copy stored reply text: they hold item ids, hashes, model
  and date labels, cited fact ids, counts and the matched fact ids per item.
- **FR-011**: The test logs of both checks are the evidence (`.autonomy/evidence/MG-723/`, written by the gate), plus
  the committed recall report when the recorded sources exist.

### Key Entities

- **Statement**: text, span, number and precision, metric (id or phrase), locator, direction, hedge, fact ids,
  checkable and reason.
- **Validation item**: a frozen MG-701 statement with its recorded stated parts and label.
- **Stored item**: an MG-672 finding or change with its cited fact ids and model and date label.
- **Recall report**: items, references, matched, recall, `no reference` count, per-item rows, labels.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 600 of 600 frozen statements yield exactly one statement with the recorded parts (0 lost, 0 merged).
- **SC-002**: Every per-song joined paragraph splits into exactly its statement count.
- **SC-003**: Two runs produce byte-identical output.
- **SC-004**: The real-text report states recall with n items and n references (or the named skip when the recorded
  sources are absent).
- **SC-005**: `ctest --preset windows-msvc-release -R "^(core\.r6_critique_splitter|core\.r6_critique_splitter_real_recall)"`
  passes.

## Assumptions

- The MG-701 set (tests/r6/critique/validation_set/) and the template list are on main before implement (pipelined
  rule); until then only specify..analyze run.
- The MG-642 stage files are local evidence (gitignored); on machines without them the real-recall test skips with a
  named reason, as `governance.r6_critique_stored_corpus` does.
- Matching a reference in the real-text recall means a split statement of that item names the cited fact's metric
  (by id or alias) or states its value within the value's written precision.
