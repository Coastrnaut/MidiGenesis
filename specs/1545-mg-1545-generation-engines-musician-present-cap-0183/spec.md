# Feature Specification: Engine control-response report

**Feature Branch**: `platform/macos-arm64` (macOS music lane; spec folder `specs/1545-mg-1545-generation-engines-musician-present-cap-0183`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1545 (generation engines, musician: present; source CAP-0183). A musician changing an engine control wants
to see what the control really did. Six acceptance items:
- AC-1: settings that give the same quantized grid are flagged (`backlog.cap_0183.ac01_mark_coupling_setting_giving_identic`).
- AC-2: restart and silent bars are marked, not reported as a failed generation (`backlog.cap_0183.ac02_mark_engine_restart_fixation_bars`).
- AC-3: each control changes only what it declares; an invariant control is not asked to change notes (`backlog.cap_0183.ac03_show_declared_effect_control`).
- AC-4: each rule-engine result lists its hard rules and a soft-rule violation count, never merging soft violations into hard failures (`backlog.cap_0183.ac04_show_hard_soft_rule_engine`).
- AC-5: matched phrases over two harmonies show the changed chord-tone share of a lead engine (`backlog.cap_0183.ac05_show_lead_engine_chord_responsivenes`).
- AC-6: the bars a parameter change altered are named (`backlog.cap_0183.ac06_show_named_bars_changed_engine_param`).
Lane rules (lead, 2026-12-12 15:15 EST): code only in src/generators, src/arrange, src/composer, src/theory and their
tests; tests written and compiled, not run. The CLI and GUI display of the report are requests.

## Amendment 2026-12-12 (lead 19:43 EST: done means reachable)

- **A person:** `midigenesis catalog <id> --control PARAM [--values A,B,...] [--declares pitch,onset,...]` prints one
  line per probed setting (identical grid, silent and restart bars, changed bars) and one with the measured and
  undeclared effects (AC-1, 2, 3, 6); `--chord-response [--chord-shift N]` prints the chord-tone shares (AC-5). Both run
  on the catalogue fixture input with the catalogue seed, like the rest of `catalog <id>`.
- **The AI:** MCP `generator.describe` takes `control`, `values`, `declares`, `chord_response` and `chord_shift` and
  returns `control_response` and `chord_response`; MCP `melody.counterpoint` takes `show_rules` and returns `rules`
  (every hard rule with its count, every soft rule with its count, `soft_violations`, `hard_ok`), never merging the two
  (AC-4). Nothing is added unless asked for; the counterpoint itself is unchanged.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04).

- Q: How is a control measured? → A: The engine runs on the given input once at the parameter's default and once per probed value, with the same seed; every other parameter stays at its default. Probed values are given by the caller; by default min, default and max.
- Q: What is the "quantized grid" of a result? → A: Each note start and end rounded to the nearest sixteenth note (a quarter of the beat at that bar), pitch ignored; two settings have an identical grid when these sets are equal.
- Q: What is a restart bar and a silent bar? → A: A silent bar is a bar of the run with no note start. A restart bar is a bar after the first whose notes, relative to its bar start (start, duration, pitch), equal the first bar's notes, so the engine began its pattern again. Both are listed per setting; the setting's status stays ok.
- Q: How is a control's declared effect given? → A: As a set of note dimensions (pitch, onset, duration, velocity, count) passed by the caller; an empty set declares an invariant control. Measured dimensions are those where any probed setting differs from the default; any measured dimension outside the declared set is an undeclared effect. An invariant control with no change has no finding, so no test demands note changes from it.
- Q: What are hard and soft rules for AC-4? → A: For the first-species counterpoint engine (MG-029), the hard rules are those its search enforces (scale, consonance, perfect start, perfect end, leap limit, no parallel or hidden perfects) and each is listed with its count of violations in the result; soft rules are style rules it does not enforce (a leap larger than a fourth, the same pitch three times in a row, more than three consecutive parallel imperfect intervals), counted separately.
- Q: How are two harmonies matched for AC-5? → A: The same input and seed, run once over the input's chords and once over the same chords moved by a given number of semitones (default 2, a whole tone: a fourth or fifth would make the old roots tones of the new chords); the report gives each run's chord-tone share against its own harmony, the share of the first run's notes against the second harmony, and whether any pitch changed.
- Q: How are changed bars named? → A: For each probed setting, the bars whose notes (relative to bar start) differ from the default's, as 1-based bar numbers.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what a control does (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a planted engine whose control only changes velocity, **When** two settings are probed, **Then** they are flagged as giving an identical grid (AC-1) and only velocity is measured (AC-3).
2. **Given** a planted engine that plays its one-bar pattern, rests a bar and restarts, **Then** the silent and restart bars are listed and the setting's status is ok (AC-2).
3. **Given** a control declared as velocity-only that also changes pitch, **Then** pitch is an undeclared effect (AC-3).
4. **Given** a control changing only bar 3, **Then** the changed bars are exactly {3} (AC-6).

### User Story 2 - Rule engines and chord responsiveness (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a first-species result, **Then** the report lists every hard rule with 0 violations and a separate soft violation count (AC-4); a planted line with a big leap counts a soft violation without failing a hard rule.
2. **Given** a lead engine that follows chords and a planted one that ignores them, **When** run over two harmonies, **Then** the first shows a changed pitch and a different chord-tone share, the second shows no pitch change (AC-5).

### Edge Cases

- An engine refusing a setting: that setting is reported failed with its error; the rest are still measured.
- An unknown parameter name: `control.unknown_param`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST list per probed setting: value, status (ok or failed with error), note count, grid identity with the default, silent bars, restart bars and changed bars (AC-1, AC-2, AC-6).
- **FR-002**: The report MUST list measured effect dimensions and undeclared effects against a declared set (AC-3).
- **FR-003**: A counterpoint rule report MUST list each hard rule with its violation count and a separate soft violation count (AC-4).
- **FR-004**: A chord-responsiveness report MUST give chord-tone shares over two harmonies for matched runs (AC-5).
- **FR-005**: Measurement MUST not change any engine output; deterministic; Qt-free core.

## Success Criteria *(mandatory)*

- **SC-001**: Every planted case in the scenarios is reported as stated.
- **SC-002**: No existing output changes (new functions only).

## Assumptions

- The CLI and GUI display of these reports are requests to their lanes.
- Tests are written and compiled, not run (owner direction 2026-12-12).

## Dependencies

- `GeneratorRegistry`, `catalogFixtureInput`, MG-029 first species (`src/theory/voice_counterpoint_instruments.cpp`).
