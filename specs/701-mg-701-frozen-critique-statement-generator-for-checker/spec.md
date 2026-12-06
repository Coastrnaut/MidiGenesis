# Feature Specification: Frozen critique statement generator for checker validation

**Feature Branch**: `feat/mg-701-amend1206` (group branch; lead rule 2026-12-05: about 5 related features per slot branch)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-701 (R6-211), theme T27 (critique and explanation faithfulness); Spec Kit prompts
docs/lab/round6/prompts.md#r6-211. Predecessors MG-659 (R6-004 frozen songs) and MG-691 (R6-069 `studio analyze --all`).
Informs paper reasons C04-R3, C06-R4 (inventory.md; moves no claim reason). Consumer: experiment E48 (stage 1, checker
validation) through the statement splitter R6-158 (MG-723) and the fact matcher R6-210 (MG-741). Basis: Jacovi and
Goldberg 2020 (doi:10.18653/v1/2020.acl-main.386); Min et al. 2023, FActScore (doi:10.18653/v1/2023.emnlp-main.741).

## Clarifications

### Session 2026-12-06

- Q: Why a separate feature? → A: So the agent that writes the checker never writes the statements it is scored on
  (User Story 2, FR-007).
- Q: What are the limits of a template set? → A: Template statements are cleaner than free model prose; E48 therefore
  also reports the splitter's recall on real stored text (R6-158) and treats stored critiques descriptively (FR-008
  README limits).
- Q: Which language and runtime? → A: English; `python -I`, standard library only, explicit sys.path insert for
  scripts/experiments/ (FR-009).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-009).
- Q: How are the 200 contradicted or unsupported statements split over the four classes? → A: 50 each of altered
  number, wrong bar, wrong direction (label contradicted) and invented metric (label unsupported); all 200 supported
  statements are "true with the stated precision" and all 200 not checkable are "taste or advice" (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A labelled statement set the checker author did not write (Priority: P1)

The engineering lead, feature agents and the research lead need a fixed set of critique statements about the R6-004
songs whose labels come from how each statement was constructed, not from the person or agent who writes the critique
checker. Validating the checker on such a set measures whether it recovers the truth, not whether its author agrees
with themselves.

**Why this priority**: E48's stage 1 (checker validation) cannot run without it, and the set must exist before any
checker code is written.

**Independent Test**: regenerate the set from the committed facts and templates; it equals the committed set byte for
byte; the counts per label and per construction class are as specified; every statement names its construction class,
its label and the fact it was built from.

**Acceptance Scenarios**:

1. **Given** the committed measured facts of the 24 R6-004 songs and the frozen template list, **When** the set is
   generated twice, **Then** both runs write identical bytes, equal to the committed set.
2. **Given** the generated set, **When** it is counted, **Then** it holds exactly 600 statements: 200 labelled
   supported, 200 labelled contradicted or unsupported and 200 labelled not checkable, each label coming from the
   construction class of the statement.
3. **Given** any statement, **When** its record is read, **Then** it carries its construction class, its label, its
   surface form and the id of the source fact it was built from (or, for an invented metric or a taste or advice
   statement, the id of the song fact it talks about), and the source fact exists in the committed facts.
4. **Given** a statement of class "true with the stated precision", **When** its number is compared with its source
   fact at the precision the statement states, **Then** they agree; **Given** a statement of class "altered number",
   **Then** they disagree at that precision.
5. **Given** a planted defect (one label changed away from its construction class, one statement text edited, one
   statement removed), **When** the check runs, **Then** it fails and names the statement.

### User Story 2 - Frozen before the checker, readable only through the manifest (Priority: P1)

The set and its templates are frozen with a sha256 manifest that is committed before the statement splitter (R6-158)
starts, and the checker features read the set only through that manifest. The generator never imports from the
checker's paths, so the checker cannot shape its own test.

**Independent Test**: the manifest lists the sha256 of the set, the template list and the facts; a changed file
fails the check; the generator's imports and file reads contain no checker path.

**Acceptance Scenarios**:

1. **Given** the committed manifest, **When** the check recomputes the sha256 of every listed file, **Then** each
   matches; **Given** a planted change to any listed file, **Then** the check fails naming the file.
2. **Given** the generator source, **When** the import check scans it, **Then** it finds no import of, and no path
   into, the checker paths (the splitter and fact-matcher modules and their test folders); **Given** a planted import
   of a checker path, **Then** the check fails naming it.
3. **Given** a checker feature, **When** it loads the set, **Then** it can do so only by reading the manifest and
   verifying each file hash (the documented loading rule), and a mismatched hash is refused.

### User Story 3 - Varied surface forms per class (Priority: P2)

So the checker is not validated on one sentence pattern, each construction class appears in several surface forms:
sentence order, number format, metric alias, locator phrasing and hedges.

**Independent Test**: count surface forms per class; every class uses at least three of the five form families.

**Acceptance Scenarios**:

1. **Given** the set, **When** forms are counted per class, **Then** each of the six classes uses at least three of the
   five surface-form families, and no single template produces more than a quarter of a class.

### Edge Cases

- A metric whose value is unknown for a song (null) is never used as a source fact.
- A fact needed for a class is missing for every song (for example no located fact): generation fails loudly; it
  never writes fewer than 600 statements or pads with duplicates.
- Two statements with identical text: generation fails (no duplicates in the set).
- An "altered number" must differ from the true value beyond the precision the statement states, never inside it.
- An invented metric name must not be a registered metric id or a documented alias.
- A "wrong bar" statement names a bar or section span that does not hold the fact; it never names the true span.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The generator MUST write exactly 600 statements: 200 supported, 200 contradicted or unsupported and
  200 not checkable, deterministically (byte-identical on regeneration) and with no model.
- **FR-002**: Every statement MUST belong to one of six construction classes, which fix its label: true with the
  stated precision (supported); altered number, wrong bar, wrong direction (contradicted); invented metric
  (unsupported); taste or advice (not checkable). Class counts: 200 true with the stated precision; 50 each of
  altered number, wrong bar, wrong direction and invented metric; 200 taste or advice.
- **FR-003**: Every statement record MUST carry: statement id, song id, text, construction class, label, surface-form
  tags, template id and the source fact id; the source fact MUST exist in the committed facts.
- **FR-004**: The facts MUST be measured facts of the 24 R6-004 songs taken from `midigenesis_ws studio analyze --all`
  (and, for bar or section locators, the song's measured section spans), captured once into a committed facts file with
  the command, the binary identity and each song's fixture hash; regeneration of the set reads only that file and the
  template list (no build needed to regenerate).
- **FR-005**: Each class MUST use several surface forms from five families (sentence order, number format, metric
  alias, locator phrasing, hedges); every class uses at least three families and no template produces more than a
  quarter of its class.
- **FR-006**: The template list, the facts and the set MUST be frozen with a sha256 manifest committed by this feature
  before the statement splitter (R6-158) starts; a changed file fails `governance.r6_critique_validation_set`.
- **FR-007**: The generator MUST import nothing from the checker paths and read no file under them; the check scans the
  generator's imports and path literals.
- **FR-008**: The README of the set MUST state the loading rule for checker features (read the manifest, verify every
  hash, refuse on mismatch), the class definitions, the counts and the limits (template statements are cleaner than
  free prose).
- **FR-009**: Offline only, zero outbound connections, 0 USD; English; `python -I`, standard library only.
- **FR-010**: CTest `governance.r6_critique_validation_set` MUST check regeneration identity, counts per label and per
  class, label-to-class agreement, source-fact existence and precision agreement, surface-form coverage, the manifest
  hashes and the import rule, with a planted-defect self-test for each failure the spec names.
- **FR-011**: Evidence MUST be written under `.autonomy/evidence/MG-701/` (the test command, its exit code, the log
  sha256 and the revision) and the manifest's set hash MUST be reported to the lead so it is recorded before R6-158
  (MG-723) starts.

### Key Entities

- **Fact**: id, song id, metric id (or section measure), value, units, locator (whole song, or a section with its bar
  span), source command.
- **Template**: id, construction class, surface-form tags, sentence pattern.
- **Statement**: id, song id, text, construction class, label, form tags, template id, source fact id, and for
  number-bearing statements the stated number and stated precision.
- **Manifest**: sha256 and size of the facts file, the template list, the set and the README; one set hash.

## Success Criteria *(mandatory)*

- **SC-001**: 600 statements with label counts 200/200/200 and 100% label-to-class agreement.
- **SC-002**: Regeneration is byte-identical (two runs, equal to the committed set).
- **SC-003**: 100% of statements cite a source fact that exists in the committed facts.
- **SC-004**: Every planted defect named in the spec (changed label, edited text, removed statement, changed listed
  file, checker import) makes the check fail and names the item.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(governance\.r6_critique_validation_set)"` lists 1 test and it
  passes.

## Assumptions

- The generator is Python in the experiment and paper-evidence pipeline (added to `scripts/experiments/validity.py`,
  run with `python -I`, standard library only), as the R6-211 prompt prescribes; the templates sit in
  `scripts/experiments/critique_templates.json`; the set, facts, manifest and README sit under
  `tests/r6/critique/validation_set/`.
- The checker paths are those of the splitter (R6-158) and fact matcher (R6-210) as the plan names them; none exists
  yet, so the import rule is checked against the planned path list.
- This feature is research-only in kind: no product source change; the only build-side change is the CTest
  registration.
