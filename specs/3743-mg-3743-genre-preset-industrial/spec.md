# Feature Specification: industrial and metal generation presets; honest genre adherence

**Feature Branch**: `feat/mg-3743-3763-genre-gen`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3743 (Music suggestion MS-14, owner decision 306; predecessor MG-635). Source: Music's CLI test
drive of build f720663c14, finding F#3: `generate --prompt "dark industrial metal at 140 bpm in E minor"` printed
"no genre word in the prompt matched a preset; using the default preset progressive_trance", and `adherence` on the
result scored 1.0 with a single tempo item, because a genre word with no preset never becomes an adherence item.

## Background

The preset catalogue has 57 genre presets. None covers industrial or metal, so prompts naming them fall back to the
default preset (the fallback is announced, never silent). The adherence check then only lists items the prompt
compiler understood (tempo, key, ...), so a song that ignored the requested genre reads as fully adherent. Words such
as "electronic", "folk" or "rap" are deliberately not aliases (they fit several presets) and fall back the same way.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Is the unmatched-genre adherence item hard (weight 2) or soft (weight 1)? → A: soft, like the existing genre item;
  it lowers the score without setting `hard_violations` (FR-006).
- Q: Should a prompt with no genre word at all get a "not checked" genre item? → A: no; nothing was asked, so the
  output stays byte-identical (User Story 2 scenario 3).
- Q: Which suggestion is given for a word with no close preset? → A: every listed word carries at least one suggested
  preset in the fixed list; words with no reasonable neighbour are not put on the list (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Industrial and metal prompts get their own presets (Priority: P1)

A songwriter asks for "dark industrial metal at 140 bpm in E minor" (or "a metal song", "thrash metal riff") and gets a
song generated from an industrial or a metal preset built from general genre traits, not the trance default.

**Why this priority**: the prompt is common in Music's work (industrial is one of the two chart dialects) and today it
silently produces the wrong style family.

**Independent Test**: resolve the planted prompts and generate one song per new preset; check the announced preset,
the tracks' programs and that generation succeeds for seeds 1..8.

**Acceptance Scenarios**:

1. **Given** the prompt "dark industrial metal at 140 bpm in E minor", **When** the preset is resolved, **Then** the
   preset is `industrial_metal`, not the fallback, and the announcement names the matched phrase.
2. **Given** the prompt "industrial", **When** resolved, **Then** the preset is `industrial_metal` (AC-1).
3. **Given** the prompts "metal", "heavy metal" and "thrash metal", **When** resolved, **Then** the preset is `metal`.
4. **Given** each new preset and seeds 1..8, **When** a song is composed, **Then** it succeeds, has one track per
   preset role, and its guitar track uses the distortion guitar program.

### User Story 2 - Adherence is honest about an unmatched genre (Priority: P1)

When a prompt names a genre word that no preset covers, `adherence` lists a failed genre item that names the word,
the fallback preset that was used, and the nearest presets ("did you mean ..."), so the score falls below 1.0.

**Why this priority**: a 1.0 score for a song that ignored the genre misleads people and agents (F#3).

**Independent Test**: run adherence with a planted prompt "punk at 150 bpm" against a planted piece whose tempo is 150.

**Acceptance Scenarios**:

1. **Given** the prompt "punk at 150 bpm" and a piece at 150 BPM, **When** adherence runs, **Then** the prompt items
   hold a failed, soft `genre` item whose requested value names "punk", whose actual value names the fallback preset
   `progressive_trance`, and whose reason says no preset matches and suggests `rock`; the score is below 1.0 (AC-2).
2. **Given** the prompt "electronic music at 120 bpm", **When** adherence runs, **Then** the genre item suggests the
   presets that word fits (more than one) and fails.
3. **Given** a prompt with no genre word at all ("a song about the sea at 90 bpm"), **When** adherence runs, **Then**
   no genre item is added and the output is unchanged from today.
4. **Given** a prompt whose genre matches a preset, **When** adherence runs, **Then** the genre item is as today (no
   reason field).

### User Story 3 - Generate says "did you mean" (Priority: P2)

The fallback notice of `generate --prompt` names the unmatched genre word and the nearest presets.

**Acceptance Scenarios**:

1. **Given** `generate --prompt "punk at 150 bpm"`, **When** it runs, **Then** the notice still says the default preset
   was used and adds that "punk" has no preset and suggests `rock`.
2. **Given** a prompt with no genre word, **When** generate runs, **Then** the notice is unchanged.

### User Story 4 - Existing presets do not change (Priority: P1)

**Acceptance Scenarios**:

1. **Given** each of the 57 earlier presets and seed 1, **When** a song is generated, **Then** the MIDI bytes are
   identical to the bytes recorded before this change (AC-3).
2. **Given** the earlier presets, **When** listed, **Then** their order, parameters and weight profiles are unchanged;
   the new presets come after them.

### Edge Cases

- "industrial metal" and "metal" both match "dark industrial metal": the longer phrase that starts first wins
  (industrial_metal), as for every alias today.
- An unmatched genre word inside a longer phrase that does match a preset (for example "punk" in a hypothetical alias)
  is not reported; the reported word is only a whole word that no accepted match covers.
- Several unmatched genre words: the first one in the prompt is reported; the others are listed in the same reason.
- The ambiguous words already documented as fallbacks ("electronic", "edm", "folk", "latin", "chill", "prog", "rap")
  become reported unmatched words with their candidate presets; they still never select a preset by themselves.
- The existing `industrial` analysis weight profile (MG-3636) and the `industrial_metal@1` brief profile keep their
  meaning: the new preset ids must not shadow the analysis profile name `industrial`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalogue MUST gain two presets after the 57 earlier ones: `industrial_metal` ("Industrial metal")
  and `metal` ("Metal"), each built only from general genre traits (tempo band, metre, key and mode, form, roles,
  engines, instruments, groove), documented with rhythmic feel, harmonic tendency, at least three style targets and a
  "general practice convention" source; no artist, band, work or recording is named or imitated.
- **FR-002**: The new presets MUST use only existing engines and instruments, and differ from every other preset in at
  least 4 of the 12 descriptor fields.
- **FR-003**: Prompt words MUST select them: "industrial", "industrial rock" and "industrial metal" select
  `industrial_metal`; "metal", "heavy metal", "thrash metal", "thrash", "doom metal", "death metal" and "nu metal"
  select `metal` (whole-word matching as today).
- **FR-004**: Each new preset MUST have an analysis weight profile derived from the authored `rock` profile (basis
  `derived:rock`); the analysis profile name `industrial` (MG-3636) MUST still resolve to its own profile.
- **FR-005**: Prompt resolution MUST record genre words of the prompt that no preset covers, from a fixed documented
  list of known genre words without a preset, each with its nearest preset(s).
- **FR-006**: When the prompt falls back and names such a word, the prompt adherence MUST add one soft `genre` item:
  requested "<word> (no preset)", actual "<fallback preset> (default)", satisfied false, and a `reason` naming the
  word, the fallback and the suggested preset(s) ("did you mean ..."). The `reason` key appears only on this item.
- **FR-007**: The fallback announcement of generate (and every caller that prints it) MUST append the unmatched word
  and its suggestions when there is one; otherwise it is unchanged.
- **FR-008**: The 57 earlier presets MUST keep their order, parameters, aliases, weight profiles and generated bytes.
- **FR-009**: The engines guide MUST list the new presets, aliases, weight bases and the list of genre words without a
  preset.

### Key Entities

- **Preset**: a genre preset of the catalogue (id, name, tempo band, key, form, grammar, roles with engine and
  instrument, groove, humanization, style targets).
- **Unmatched genre word**: a word from the fixed list of genre words without a preset, with its suggested presets.
- **Genre adherence item**: one prompt adherence item (constraint, requested, actual, hard, satisfied, reason).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted industrial and metal prompts (8 prompts) resolve to the new presets.
- **SC-002**: The planted unmatched-genre prompt scores below 1.0 and its genre item carries a reason with at least one
  suggestion; the planted no-genre prompt's adherence output is byte-identical to before.
- **SC-003**: 57 of 57 earlier presets generate byte-identical MIDI for seed 1 compared with the recorded hashes.
- **SC-004**: Both new presets compose for seeds 1..8 without error.

## Assumptions

- "Honest adherence" covers the fallback case of the ledger scope; a prompt with no genre word at all is not a genre
  failure (nothing was asked).
- The unmatched genre words are a short fixed list in the product (no fuzzy spelling guesses), so the check is
  deterministic and never flags ordinary words.
- Preset ids: `industrial_metal` mirrors the existing brief profile name; `industrial` alone is not used as a preset id
  because it is the MG-3636 analysis profile name.
- The new presets carry no calibrated metric bands (bands were an MG-635 deliverable for its five presets only).
