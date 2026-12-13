# Feature Specification: Recipe descriptions state how they differ from their base preset

**Feature Branch**: `platform/macos-arm64` (macOS music lane; spec folder `specs/1444-mg-1444-brief-adherence-report-musician-present`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1444 (brief adherence report, musician: present; source CAP-0130; nearest MG-211, MG-559, MG-027, MG-084,
MG-716). AC-1: every recipe description states where it differs from its base genre preset (at least one named role,
strategy or range), and a catalogue check fails a recipe whose description repeats the preset text. Test
`core.recipes.differs_from_preset_stated` [fail: a recipe description copies the preset description word for word].
Lane rules (lead, 2026-12-12 15:15 EST): code only in src/generators, src/arrange, src/composer, src/theory and their
tests. Tests are written and compiled, never run ("written, not run").

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04).

- Q: How is a tempo range written so the check can find it? → A: "<min>-<max> BPM" with the numbers in shortest form (100, not 100.0), case-insensitive (FR-002).
- Q: Should the check join `validateRecipe` so every recipe document is checked? → A: No; a separate catalogue check, so user recipe documents that validate today are not refused (FR-006).
- Q: Does "repeats the preset text" mean the whole preset description or any shared phrase? → A: The whole preset description contained word for word; shared single phrases ("backbeat drums") are normal genre words (FR-003).

## User Scenarios & Testing *(mandatory)*

The user is a musician choosing a recipe (a curated combination of the existing engines on top of a genre preset) and
wanting to know what the recipe adds to the preset it starts from.

### User Story 1 - Read what a recipe changes (Priority: P1)

A musician lists the recipes. Each description must say where the recipe differs from its base preset, so the musician
can tell a recipe apart from simply choosing the preset. A description that only repeats the preset's own text tells
them nothing and is caught by a catalogue check.

**Why this priority**: it is the whole acceptance criterion.

**Independent Test**: the catalogue check runs over the built-in recipes and over planted recipes.

**Acceptance Scenarios**:

1. **Given** the built-in recipe catalogue, **When** the check runs, **Then** it reports no finding: every description
   names at least one way the recipe differs from its preset.
2. **Given** a recipe whose description contains its preset's description word for word, **When** the check runs,
   **Then** it reports `recipe.description_copies_preset` for that recipe (AC-1 planted failure).
3. **Given** a recipe whose description names no difference (no differing role, strategy or range), **When** the check
   runs, **Then** it reports `recipe.description_no_difference`.
4. **Given** a recipe that differs from its preset only in tempo range, **When** its description names that range
   ("100-120 BPM"), **Then** the check reports no finding.

### Edge Cases

- A recipe whose roles, strategies, instruments and tempo range all equal the preset's has no difference to name; it
  is reported with `recipe.description_no_difference`.
- A recipe on an unknown preset is left to the existing validation (`recipe.unknown_preset` style findings); this check
  reports nothing for it.
- Role names are matched as whole words, case-insensitive ("pad" does not match "padding"); strategy ids and tempo
  ranges are matched as written, case-insensitive.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The differences of a recipe from its base preset MUST be computed from the recipe and the preset alone: a
  role (by track role) the recipe adds or drops, a role whose strategy or instrument differs, and a tempo range
  (min-max) that differs.
- **FR-002**: A description MUST name at least one difference: the role name of an added, dropped or changed role (whole
  word), the changed strategy id, or the recipe's tempo range written "<min>-<max> BPM"; otherwise the check reports
  `recipe.description_no_difference` (field `description`).
- **FR-003**: A description that contains the preset's description word for word MUST be reported with
  `recipe.description_copies_preset` (field `description`).
- **FR-004**: The catalogue check MUST run over every recipe of a catalogue and report the findings in catalogue order
  with the recipe id in the field path (`recipes[<id>].description`).
- **FR-005**: Every built-in recipe MUST pass the check. Built-in descriptions that name no difference today are
  rewritten to name one; ids, versions, roles, ranges and every other field stay unchanged.
- **FR-006**: The check MUST NOT be part of `validateRecipe`: user recipe documents that validate today keep validating
  and composing exactly as before.
- **FR-007**: The check MUST be deterministic and offline, in the Qt-free core.

### Key Entities

- **Preset difference**: one way a recipe departs from its base preset (role added, dropped, changed; tempo range).
- **Description finding**: code, field path, message, as the existing recipe findings.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 findings on the built-in catalogue (5 recipes).
- **SC-002**: The planted copied description is reported in 100% of runs.
- **SC-003**: Every built-in recipe's composed song is unchanged by this feature (only description text changes).

## Assumptions

- "Range" covers the tempo range; pitch ranges are not counted because every pitched recipe role declares one and the
  preset declares none, so naming one would not show a real departure.
- Two built-in descriptions (pop_first_sketch, trap_first_sketch) name no difference today; their recipes equal their
  presets' roles exactly and differ in tempo range and form. Their text gains one sentence naming the tempo range. No
  lifecycle record or fixture holds their document hash, so the version stays 1 (decision recorded for the lead).
- Tests are written and compiled, not run (owner direction 2026-12-12).

## Changed outputs

- The descriptions of the built-in recipes `pop_first_sketch` and `trap_first_sketch` change: each gains one sentence
  naming its tempo range ("It differs from the pop preset in a shorter four-section form and a 100-120 BPM tempo
  range."; trap: "130-150 BPM"). They appear in the recipe document (`recipes show`, `recipeToJson`). Nothing else
  changes. No recorded hash covers these descriptions, the version stays 1, and the composed song and compose manifest
  do not contain the description (lead, 2026-12-12 18:46 EST: fine if every recorded hash stays the same). Checked
  2026-12-12: the document hash (`recipeDocumentSha256`) is computed when tests run, never committed;
  `tests/fixtures/recipes/first-sketch-expect.json` has no description; the old text remains only in the separate
  user document `tests/evidence/kit/recipes/pop_first_sketch_v2.json`, which is a version 2 document of its own.

## Dependencies

- MG-1068 recipes (`src/generators/recipes.cpp`), MG-250 genre presets (`src/generators/genre_profiles.cpp`).
- Lead: test-audit and dispositions rows for `core.recipes.differs_from_preset_stated`.
