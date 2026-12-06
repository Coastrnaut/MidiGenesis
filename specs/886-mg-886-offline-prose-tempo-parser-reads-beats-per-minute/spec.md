# Feature Specification: Offline prose tempo parser reads "beats per minute" and never defaults silently

**Feature Branch**: `feat/mg-740-886-replay-cli-fixes` (group branch, slot 8)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-886 (engineering amendment followups1206; MG-716 finding). On the offline plan path a paraphrased tempo
such as "124 beats per minute" (robustness template `syn_tempo_unit`, briefs main-01-p03 and main-01-p08) is not
recognised and the plan silently uses 120 BPM. Dependencies MG-716, MG-651, MG-652.

Trace (2026-12-06, lead of slot 8): `studio song create` builds its offline plan from the brief through the brief's
plan pre-fill, which reads a tempo written only in the prose with the composer brief's own prose reader (EP-25, forms
`<n> BPM`, `<n>bpm`, `<n>-bpm`, `BPM: <n>`). It is a separate parser from the prompt compiler's tempo grammar, which
already reads "beats per minute". The fix belongs in that prose reader (Qt-free composer core).

## Clarifications

### Session 2026-12-06

- Q: Which existing tests prove historical results unchanged? → A: `core.prompt_tempo` (Round 1 and current prompt
  grammars, untouched code) and `core.composer_brief` (the prose reader's existing cases); both must pass unchanged.
- Q: Which surfaces announce a not-understood tempo phrase? → A: `studio song create` (the offline plan path of the
  finding); the studio page and other callers of the prose reader keep their behaviour, and the reader exposes the
  not-understood phrases so they can announce them later (reversible scope decision).
- Q: Is `tempo N` read when N is followed by a unit (`tempo 124 BPM`)? → A: Yes, the value is N either way; a phrase is
  counted once.
- Q: Are tempos written in words read (`one hundred fifty-four beats per minute`, the harness template
  `syn_tempo_words`)? → A: Yes, before a unit (found by the first test run: the harness's only remaining silent tempo
  default; reversible lead decision). Forms with a `bpm` unit or prefix, which the reader already read, keep priority
  when the prose states several tempos, so earlier results do not change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every common way of writing a tempo is read (Priority: P1)

A person (or an agent) writes the tempo in the brief's prose in any common form and creates a song offline.

**Why this priority**: the plan silently ignores the stated tempo today.

**Independent Test**: `core.r6_prose_tempo_units`, `cli.r6_brief_robustness`.

**Acceptance Scenarios**:

1. **Given** prose with `N bpm`, `N BPM`, `NBPM`, `N-bpm`, `N beats per minute`, `N beats a minute` or `tempo N`
   (N from 20 to 300), **When** the offline plan is made, **Then** its tempo is N.
2. **Given** the brief-perturbation harness on main-01 and main-08, **When** it runs, **Then** the report shows 0 silent
   tempo defaults, including every `syn_tempo_unit` paraphrase.

---

### User Story 2 - A tempo the reader cannot use is announced (Priority: P1)

**Why this priority**: a silent default hides that the stated tempo was ignored.

**Independent Test**: `core.r6_prose_tempo_units`, `cli.r6_brief_robustness`.

**Acceptance Scenarios**:

1. **Given** prose with a tempo-like phrase whose value cannot be used (for example `tempo 2`, `900 beats per minute`)
   and no structured tempo, **When** the offline plan is made, **Then** the result carries a warning naming the phrase
   and the tempo the plan uses instead.
2. **Given** prose without any tempo-like phrase, **When** the plan is made, **Then** no tempo warning appears.

---

### User Story 3 - Historical results stay the same (Priority: P2)

**Independent Test**: `core.prompt_tempo` and `core.composer_brief` unchanged.

**Acceptance Scenarios**:

1. **Given** the Round 1 prompt tempo grammar, **When** its tests run, **Then** results are byte-identical (the prompt
   compiler is not changed).
2. **Given** prose the prose reader already understood, **When** it is read, **Then** the result is unchanged.

### Edge Cases

- `3 bpms`, `a 1990s pop song`, `tempo` without a number: not a tempo and not a tempo-like phrase (no warning).
- Several tempo phrases: the first usable one is taken (as today); unusable ones before it are not announced when a
  usable one exists.
- A structured tempo in the brief always wins; then the prose is not read and nothing is announced.
- Decimal values (`124.5 bpm`) are read as today (up to 4 integer digits) and rounded by the plan; a number glued to
  letters or a period before it (`v2bpm`, `.5 bpm`) is not a number.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The brief prose tempo reader MUST read the forms `<n> bpm` (any case, with optional space, hyphen, colon
  or equals sign), `<n>bpm`, `<n> beats per minute`, `<n> beats a minute`, `bpm <n>`, `bpm: <n>` and `tempo <n>`
  (also `tempo: <n>`, `tempo of <n>`), with n from 20 to 300 BPM. Before a unit, n may also be written in English
  words (`ninety`, `seventy-two`, `one hundred fifty-four`, `two hundred and ten`; robustness template
  `syn_tempo_words`).
- **FR-002**: A tempo-like phrase (a number with a tempo unit, or `bpm`/`tempo` followed by a number) whose value is
  outside 20..300 MUST be reported by the reader as not understood.
- **FR-003**: `studio song create` MUST announce each not-understood phrase as a warning when the brief has no
  structured tempo and the prose gives no usable tempo: `tempo phrase '<phrase>' not used (outside 20..300 BPM); the
  plan uses <N> BPM`.
- **FR-004**: The prompt compiler's Round 1 and current tempo grammars MUST NOT change (byte-identical results).
- **FR-005**: `cli.r6_brief_robustness` MUST require 0 silent tempo defaults in its report.

### Key Entities

- **Tempo-like phrase**: the text span of a number with a tempo unit or a tempo keyword with a number, and its value.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of the 7 listed forms parse to N in `core.r6_prose_tempo_units`.
- **SC-002**: 0 silent tempo defaults in the robustness report (main-01, main-08 and their paraphrases).
- **SC-003**: 0 changed results in the existing composer brief and prompt grammar tests.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(cli\.r6_brief_robustness|governance\.r6_brief_robustness_selftest|core\.r6_prose_tempo_units)$"`
  reports 3 tests, all passing; the run log is kept under `.autonomy/evidence/MG-886/`.

## Assumptions

- The warning goes into the existing warnings of the song create result (text `warning:` lines and JSON `warnings`).
- The range 20..300 is the existing brief tempo range (kMinBriefTempo..kMaxBriefTempo); it is not changed.
- Offline only; no provider.
