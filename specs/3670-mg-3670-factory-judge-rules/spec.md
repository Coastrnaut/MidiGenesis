# Feature Specification: Factory judge hold rules and rule sets (MG-3670)

**Feature Branch**: `feat/mg-3657-factory-post` (group branch; spec folder `specs/3670-mg-3670-factory-judge-rules`)

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 200 ("full feature parity with the funk and industrial harness"); ledger MG-3670 AC-1 every
judge.py hold rule is a product guard with a named code, with two rule sets, judge-400 (as the 400 were delivered) and the
12-16 strict set, the set recorded per song; AC-2 planted fixtures per rule. Parity checklist rows 100-115 and part G-4.

## Background

MG-3657 ported the factory judge's number checks into product guards (`mg.factory.judge/1`). The harness judged the 400
delivered songs under one rule set and changed one rule on 2026-12-16 (Music, decision 126): before, more than 4 unreadable
chart lines held a song and 1-4 were only noted; after, any unreadable line holds, and checker warnings never hold but go
back to the writer. To re-judge the 400 as delivered and to judge new songs strictly, both sets must exist side by side,
named, and every song must say which set judged it. The harness also wrote facts about each song (bars, length, lanes used,
track roles, and the industrial tuning) into its notes and index; these must come from the product as well.

## Clarifications

### Session 2026-12-17

- Q: Which rule set applies when the person names none? → A: `judge-strict`; `judge-400` only on request (re-judging the
  400 as delivered).
- Q: Where does the warnings remark live? → A: in its own guard `factory.judge.warnings`, verdict pass or remark, never hold,
  so the unreadable guard counts errors only.
- Q: Under judge-400, what if the compiler refuses a chart with 1-4 errors? → A: the song is held with
  `factory.build.failed` naming the compiler's code; the unreadable guard still reports its remark.
- Q: Are track roles recorded for funk too? → A: yes, roles, own and doubles are facts for both profiles; only the
  `own_parts` hold is industrial.
- Q: Can an override clear `factory.judge.unreadable`? → A: yes, as an override event like any other guard waiver; the
  rule set recorded on the attempt never changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Judge a song under a named rule set (Priority: P1)

A person posts a reply and chooses the rule set (`judge-strict` by default, or `judge-400` to reproduce the delivered 400).
The song record names the set, the rule id of every hold and remark, and a constants hash that differs between the sets.

**Why this priority**: Without named sets the 400 cannot be re-judged as delivered, and strict credit cannot be told apart
from historical credit.

**Independent Test**: Post the same chart with 2 unreadable lines under each set: strict holds with
`factory.judge.unreadable`, judge-400 gives a remark only; everything else in the two judgements is identical apart from the
set name and constants hash.

**Acceptance Scenarios**:

1. **Given** a chart with no unreadable lines, **When** it is judged under either set, **Then** the unreadable guard passes
   and the judgement names the set.
2. **Given** a chart with 1-4 unreadable lines that still makes notes, **When** judged under judge-400, **Then** the song is
   built, the unreadable guard is a remark naming the count, and the song can be ready.
3. **Given** the same chart, **When** judged under judge-strict, **Then** the song is held with `factory.judge.unreadable`.
4. **Given** 5 or more unreadable lines, **When** judged under judge-400, **Then** the song is held.
5. **Given** a chart with checker warnings only, **When** judged under either set, **Then** the song is not held and a
   remark "N checker warnings (fed back to the writer)" names up to four of them.

---

### User Story 2 - Every harness hold rule has a planted test (Priority: P1)

A maintainer can see, for each hold rule and profile (funk and industrial), one planted failing song and one passing song.

**Why this priority**: The ledger requires planted fixtures per rule; without them a ported threshold could drift unseen.

**Independent Test**: The judge's unit test holds a planted pass and fail for each rule and profile and passes.

**Acceptance Scenarios**:

1. **Given** the list of hold rules (FR-003), **When** the unit tests run, **Then** each rule has a planted hold and a
   planted pass under its profile, and the industrial-only and funk-only rules report `not_applicable` under the other.

---

### User Story 3 - Facts for notes and index (Priority: P2)

The song record carries the facts the harness wrote into notes and the index: bars, seconds, lanes used, own parts, doubles,
the role of every track, and for industrial songs the tuning taken from the lowest guitar note.

**Why this priority**: Notes (MG-3663) and the index (MG-3658) read these facts; they must come from the product.

**Independent Test**: A planted industrial song whose lowest guitar note is D2 reports tuning "drop D"; a lane that copies
another reports "deliberate double of X"; an empty lane reports "empty".

**Acceptance Scenarios**:

1. **Given** an industrial song with its lowest guitar note at MIDI 38, **When** judged, **Then** the tuning fact is "drop
   D"; a lowest note outside the table gives no tuning fact.
2. **Given** a funk song, **When** judged, **Then** no tuning fact is recorded.

### Edge Cases

- Under judge-400 a chart with 1-4 errors that the compiler refuses is held with `factory.build.failed`.
- A chart with unreadable lines that makes no notes at all is held with `factory.build.nothing_written` under both sets.
- An unknown rule set name is a usage error (exit 2) and writes nothing.
- A hold reason recorded in a post record always names the rule set; an override of `factory.judge.unreadable` is an
  override like any other and never changes the set.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** Two rule sets exist: `judge-400` (the rules the 400 were delivered under) and `judge-strict` (the 2026-12-16
  rules). They differ only in the unreadable-line rule (FR-002); every other threshold is the same version-1 constant.
- **FR-002** A guard `factory.judge.unreadable` counts the chart check errors. judge-400: more than 4 hold, 1-4 are a
  remark. judge-strict: any error holds. Under both sets, chart check warnings never hold; they become a remark "N checker
  warnings (fed back to the writer)" naming at most four, in the guard `factory.judge.warnings` (pass or remark, never
  hold).
- **FR-003** Every harness hold rule is a guard with a named code (already ported in MG-3657 and kept unchanged):
  `no_end`, `track_layout`, `few_lanes` (funk 3, industrial 18), `length` (funk 90-300 s, industrial 90-270 s), `silence`
  (over 2 s; up to 4 s allowed when the plan words name it), `copied_bars` (funk hold over 60%, remark over 35%; industrial
  hold over 35%), `equal_chorus` (funk hold over 16, remark over 8; industrial hold over 8), `clashes` (over 40: funk remark,
  industrial hold), `warnings` (remark only, FR-002), `machine_off` (industrial), `own_parts` (industrial, fewer than 12), `flat_loudness`, `range`,
  `stuck_note` (funk), `three_hands` (remark only), plus `unreadable` (FR-002).
- **FR-004** `factory post` takes `--rules judge-400|judge-strict` (default `judge-strict`); an unknown name is
  `factory.usage` (exit 2). Under judge-400 a chart with 1-4 errors is still compiled, and the song is built when the
  compiler gives notes; its MIDI is then recorded as built under judge-400 (not the bytes of `midi-export`, which refuses
  such charts).
- **FR-005** The judgement and the post record name the rule set (`rule_set`), and every guard result names its rule id
  (`<rule set>/<code>`). The constants hash covers the rule set, so the two sets have different hashes.
- **FR-006** The judgement records facts: bars, seconds, lanes used, own parts, doubles, track roles (lane -> own part |
  split of the drum kit | deliberate double of X | empty), and for industrial songs a tuning fact from the lowest guitar note
  (40 standard E, 39 E flat, 38 drop D, 37 drop C sharp, 36 drop C, 35 drop B, 34 drop B flat, 33 drop A; none otherwise).
- **FR-007** Tests hold a planted pass and fail per rule and profile, the unreadable rule under both sets, and the tuning
  and roles facts. Offline, no model call, no Python; Qt-free core.

### Key Entities

- **Rule set**: a name (`judge-400` or `judge-strict`) and the unreadable-line rule; part of the constants hash.
- **Guard result**: code, rule id, verdict (pass, hold, remark, not_applicable), value, message.
- **Facts**: bars, seconds, lanes used, own, doubles, roles, tuning (industrial).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** The same chart judged under the two sets differs only in the unreadable guard, the set name and the constants
  hash in 100% of tested charts.
- **SC-002** Every rule in FR-003 has at least one planted hold and one planted pass that the tests check.
- **SC-003** 100% of hold reasons in a post record name the rule set.
- **SC-004** The tuning fact matches the table for every lowest guitar note 33-40 in tests.

## Assumptions

- The harness's "unreadable" count maps to the product chart check's error findings; its "warnings, uneven drum rows and
  short bars" map to the check's warnings (the product check reports uneven rows as warnings).
- Guitar lanes for the tuning fact are the industrial dialect's rhythm guitar lanes (GTL, GTR, GTW, GTS, CLEAN) as the
  harness read them; a song with no guitar notes has no tuning fact.
- Re-judging the delivered 400 themselves (G-6) is out of scope; this feature provides the rule set it needs.
