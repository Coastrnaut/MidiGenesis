# Feature Specification: Seeded brief generation and automatic grammar validation (MG-1874)

**Feature Branch**: `feat/r7-g049-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1874 (source CAP-0349 part 3, actor researcher, artifact F16 brief generator). Acceptance AC-3: "The
generator draws the five choices (plan, tempo, tonic, mode, character) from the seed by the grammar-v3 section 3 sha256
rule and writes byte-identical fields for the same seed and grammar hash. The checker applies V1-V8 automatically. V9
(description against D1-D7) and the copying and artist-imitation checks stay reading checks outside the generator."

Grammar v3 is research's `grammar-v3.md` (H1 staging), sha256
`6ae567c4efb322a88501e477e8ad2abf241af090e38b4fba807fdd59ad0feafb`, readable at revision 7986c1190 and kept on
research/paper. Its fields, plans, lists, seed rule and test vector are the source of this feature.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: What is the exact text of each field line? → A: Grammar v3 section 6's template: `meter: 4/4`, `length: 32 bars`, the four F3 role lines, `plan: P<n>`, `section <L>: bars <a>-<b>; required roles: drums, bass, piano, lead`, `tempo: <bpm> BPM`, `key: <tonic> <mode>`, `character: <word>`, `initial notes: none`, then `description: <text>` (written by the writer).
- Q: How is a sentence counted for V8? → A: A sentence is a run of text ending in `.`, `!` or `?` that is followed by a space or the end of the line; text after the last end mark counts as one more sentence; words are runs of characters between spaces (grammar section 4).
- Q: Where does the checker get k and the seed for V7? → A: From `--seed HEX --k N` on the check command; without them V7 is reported as not applicable (evaluation-stream briefs have no seed).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Generate a dev brief's fields from the seed (Priority: P1)

A researcher with the 32-byte dev seed generates the fields of dev brief k (1..8): fixed fields F1, F2, F3 and F9, the
seed-chosen plan (F4) with its section lines (F5), and the seed-chosen tempo, key and character (F6-F8). The same seed,
k and grammar hash always give the same bytes, so a custodian can recompute them.

**Why this priority**: the dev stream's fields must come from the seed alone and be recomputable.

**Independent Test**: the zero seed with k = 1 gives the grammar's test vector: P1, 112 BPM, B minor, dark.

**Acceptance Scenarios**:

1. **Given** the zero seed and k = 1, **When** generated, **Then** the fields are plan P1 (sections A 1-16, B 17-32),
   tempo 112 BPM, key B minor, character dark, and the per-choice digests equal the test vector.
2. **Given** the same seed, k and grammar hash twice, **When** generated, **Then** the outputs are byte-identical.
3. **Given** a grammar hash other than grammar v3's, **When** generating, **Then** it is refused with
   `evidence.brief.grammar_unknown` and nothing is written.
4. **Given** a seed that is not 64 hex characters, or k outside 1..8, **When** generating, **Then** it is refused.

### User Story 2 - Check a brief against V1-V8 (Priority: P1)

A researcher checks a written brief (fields plus the writer's description line). The checker applies V1-V8 and lists
every failed rule by id; V9 and the copying and artist-imitation checks are reported as reading checks it does not run.

**Independent Test**: the generated fields plus a valid description pass; one planted brief per rule fails with that
rule's id.

**Acceptance Scenarios**:

1. **Given** a brief that meets V1-V8, **When** checked, **Then** the result passes and lists V9, copying and
   artist-imitation as reading checks not run.
2. **Given** one planted defect per rule V1-V8, **When** checked, **Then** the failed list holds that rule's id.
3. **Given** a dev brief whose F4/F6/F7/F8 differ from the values computed from the seed for its k, **When** checked
   with the seed and k, **Then** V7 fails; without a seed, V7 is reported as not applicable.

### Edge Cases

- A description with 4 sentences or 61 words fails V8; sentences end at `.`, `!` or `?` followed by a space or the end.
- Lines end with LF; a brief with CR bytes fails V1.
- Unknown extra lines fail V1.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The generator MUST compute each choice c in (plan, tempo, tonic, mode, character) as: sha256 of the 32
  seed bytes then the ASCII of `F16-grammar|dev|<k>|<c>`; the first 8 digest bytes as a big-endian unsigned number;
  index = that number modulo the list length (plan 4, tempo 9, tonic 12, mode 2, character 12).
- **FR-002**: It MUST write the fields F1-F9 in grammar order, each line ending with LF, with the F3 block and the plan
  sections copied byte for byte from grammar v3, and no description (the writer adds it).
- **FR-003**: It MUST refuse any grammar hash other than grammar v3's sha256 and record the hash it used.
- **FR-004**: The checker MUST apply V1-V8 exactly as grammar v3 section 5 states them and list failures by rule id.
- **FR-005**: The checker MUST report V9 and the copying and artist-imitation checks as reading checks it does not run.
- **FR-006**: Both run offline, read only their input, and never call a provider.
- **FR-007**: Test `evidence.brief_grammar` MUST cover the test vector, determinism, the refusals and one planted defect
  per rule V1-V8.

### Key Entities

- **Brief fields**: the text lines F1-F9 (F3 four lines, F5 one per section).
- **Generation result**: schema `mg.brief.generate/1` with grammar_sha256, k, the five choices (index, value, digest) and
  the field text.
- **Check result**: schema `mg.brief.check/1` with pass, failed rule ids, rules applied, reading checks not run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The zero-seed k = 1 output matches all 5 digests and values of the grammar's test vector.
- **SC-002**: 8 of 8 planted rule defects are reported with their rule id; the valid brief passes.
- **SC-003**: Two generations with the same inputs are byte-identical.

## Assumptions

- Only the dev stream is generated; evaluation, pilot and reserve briefs are written by their writer (grammar §3).
- The description line is the writer's; the generator never writes one.
