# Feature Specification: Deterministic brief paraphrase templates

**Feature Branch**: `feat/mg-669-originality-screen` (group branch; lead rule 2026-12-05: about 5 related features per slot branch)

**Created**: 2026-12-05

**Status**: Draft

**Input**: MG-713 (R6-141), theme T24 (metamorphic and property-based robustness); Spec Kit prompts
docs/lab/round6/prompts.md#r6-141. Predecessors MG-659 (R6-004 briefs and target sidecars), MG-651, MG-652 (all pass).
Paper reasons C01-R1, C01-R3. Basis: Chen et al. 2018 (doi:10.1145/3143561), Segura et al. 2016
(doi:10.1109/TSE.2016.2532875), Bhagat and Hovy 2013 (Computational Linguistics 39(3), doi:10.1162/coli_a_00166).
First consumer: R6-142 (MG-716), the first feature that runs the brief parser.

## Clarifications

### Session 2026-12-05

- Q: Why no LLM paraphrases? → A: They are not reproducible and cost money; templates make the relation hold by
  construction (FR-001).
- Q: How many templates per paraphrase? → A: 1 to 3, chosen by seed from the 20261203 family; the combination is
  recorded per file (FR-002).
- Q: Locale? → A: English only; numbers in words up to two hundred (FR-009).
- Q: Why a published typology? → A: Templates written by someone who has read the parser would test the forms the
  parser already handles; drawing the classes from Bhagat and Hovy 2013 and freezing them before the parser is read
  keeps the paraphrases independent of the implementation (review finding 8; FR-005, FR-007).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Paraphrased briefs with the same targets (Priority: P1)

Experiment runners, agents scripting the studio CLI and the lead verifying evidence need, for each of the 24 frozen
R6-004 briefs, a set of paraphrases that say the same thing in other words, so a later harness can check that the
planner extracts the same explicit targets (tempo, metre, key, length, sections, genre) from the original and from each
paraphrase. The relation "same explicit targets" must hold by construction, without a model.

**Why this priority**: metamorphic robustness testing needs inputs whose expected output is known without an oracle.

**Independent Test**: regenerate the set; it equals the committed files byte for byte; every paraphrase's target
record equals its brief's sidecar.

**Acceptance Scenarios**:

1. **Given** the 24 briefs and their sidecars, **When** the set is generated twice, **Then** both runs write identical
   bytes and 10 distinct paraphrases per brief (240), each different from its original text.
2. **Given** a paraphrase, **When** its record is read, **Then** it carries its brief's sidecar targets unchanged and
   lists the templates applied with their typology class.
3. **Given** a paraphrase, **When** the template-level audit runs, **Then** every explicit target stated in the brief
   is still stated with the same value and no other value of that kind appears (no dropped or added constraint).

### User Story 2 - Classes from a published typology, frozen before the parser is read (Priority: P1)

The paraphrase forms must not be chosen by someone who knows which forms the parser handles. Each template carries
exactly one class from the quasi-paraphrase typology of Bhagat and Hovy 2013, restricted to classes that are strictly
meaning-preserving; every other class of the typology is listed as excluded with its reason.

**Independent Test**: every template has exactly one class from the frozen list; the README names every excluded class
with a reason; the set's manifest hash is committed.

**Acceptance Scenarios**:

1. **Given** the template table, **When** the typology check runs, **Then** every template has exactly one class tag
   and every tag is in the frozen used-class list.
2. **Given** the README, **When** the typology check runs, **Then** every typology class not used is listed with a
   reason.
3. **Given** a planted bad template (no class, two classes, or a class outside the list), **When** the check runs,
   **Then** it fails naming the template.

### Edge Cases

- A brief offers too few applicable templates for 10 distinct paraphrases: generation fails loudly (never fewer than
  10, never a duplicate).
- A target the brief does not state in text (sidecar `stated_in_text: false`) is never introduced by a paraphrase.
- Approximate or inferable wording in a brief (for example "around 170", "waltz time") is left untouched.
- A paraphrase that changes a number, a metre, a key or a section count is a failure of the audit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The generator MUST produce exactly 10 distinct paraphrases for each of the 24 R6-004 briefs (240) with
  deterministic templates and no model, byte-identical on regeneration.
- **FR-002**: Each paraphrase MUST apply 1 to 3 templates chosen by a seeded draw from the 20261203 seed family; the
  combination (template ids, classes, seed) MUST be recorded per paraphrase.
- **FR-003**: Each paraphrase record MUST carry its brief's sidecar targets unchanged.
- **FR-004**: A template-level audit MUST show for every paraphrase that each explicit target stated in the brief is
  still stated with the same value and that the multiset of stated numbers, metres and keys is unchanged.
- **FR-005**: Every template MUST carry exactly one class from the frozen used-class list, which is a subset of the
  Bhagat-Hovy 2013 quasi-paraphrase classes limited to strictly meaning-preserving ones.
- **FR-006**: The README MUST list every typology class that is not used, with the reason (can drop, change or blur a
  target, or needs inference to recover it), and every scope form that has no typology class.
- **FR-007**: The template tables MUST be written from the typology and the R6-004 sidecar fields only; no parser
  source (src/ai/ or any other) is read by this feature.
- **FR-008**: A sha256 manifest of the paraphrase files and the README MUST be committed by this feature, before any
  feature that runs the parser.
- **FR-009**: English only; numbers in words up to two hundred.
- **FR-010**: Offline only, zero outbound connections, 0 USD.
- **FR-011**: CTests `governance.r6_paraphrase_set` (regeneration and manifest), `governance.r6_paraphrase_targets`
  (targets and audit) and `governance.r6_paraphrase_typology` (class tags and excluded list), each with a planted-defect
  self-test.

### Key Entities

- **Template**: id, one typology class, the target field it touches (or none), a rewrite rule.
- **Paraphrase record**: brief id, paraphrase id, seed, text, templates applied (id and class), the sidecar targets.
- **Manifest**: sha256 of every paraphrase file and of the README, and one set hash.

## Success Criteria *(mandatory)*

- **SC-001**: 240 paraphrases, 10 per brief, all distinct from each other and from the original text.
- **SC-002**: 100% of paraphrases carry targets equal to their sidecar and pass the audit.
- **SC-003**: 100% of templates carry exactly one class from the frozen list; 100% of unused typology classes are listed
  with a reason.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(governance\.r6_paraphrase_set|governance\.r6_paraphrase_targets|governance\.r6_paraphrase_typology)"`
  lists 3 tests and they pass.

## Assumptions

- The generator is Python in the experiment and paper-evidence pipeline (`scripts/experiments/validity.py`, run with
  `python -I`, standard library only), as the R6-141 plan prompt prescribes and the owner's 2026-12-05 rule allows for
  that folder; it is added to the existing file.
- Files live under tests/r6/metamorphic/briefs/ (one JSON file per brief, a manifest and a README).
