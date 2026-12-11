# Feature Specification: tools/ledger and tools/evidence without rounds

**Feature Branch**: `specs/r8-1187-1196` (spec folder `specs/1191-mg-1191-tools-ledger-and-tools-evidence-without-rounds`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1191 (allocated from the engineering allocation draft, section F3 "remove rounds"; batch R1). Owner, PM
session 2026-12-10 18:14/18:15 EST: remove round wording from all live files, frozen kept. Scope as drafted:
"round.cpp, round_amend6.cpp and round-named commands/options renamed (old flags kept as aliases); ledger dated round
blocks untouched as data. Research B28: bind.cpp's round-plan glob and the plan generator read the backlog view (CR-19
plan.md); generated outputs identical for recorded features; frozen generator records kept." Acceptance as drafted:
"must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; `mg_ledger validate`
unchanged on the current ledger". Predecessor: MG-1185 (the check and its ratchet).

Measured on `c034e1d7c` (read-only, plain case-blind word search; the inventory gives exact rows):

- `tools/ledger` (54 files, about 354 lines with a round word, 101 of them whole-line comments). The files
  `round.cpp`, `round.h` and `round_amend6.cpp` carry the word in their names. Commands people type:
  `mg_ledger round bootstrap|amend ...` and `mg_ledger extend --round N`. The ledger file keeps dated blocks with keys
  such as `round6` and `round8`; the tool reads them by those keys (data, not wording). It also reads paths under
  `docs/lab/engineering/rounds/` (the Round 6 id map, the Round 8 plan, the archive), and `bind` finds plan files by the
  name pattern "rounds/round*/round*-plan.md".
- `tools/evidence` (203 files, about 337 lines, 146 of them whole-line comments): mostly plan ids such as `R6-211`
  (152) and "Round N" history (128). Its entry programs port frozen experiments; their outputs are registered and must
  stay byte-identical.
- Other meanings, not round wording: the `roundtrip` command and the `roundtrip` arm of entry e49, a `round` key in
  entry e02 (a rounding value), and the `round-numeric` review order of `tools/evidence/sources.cpp`.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Which plain words replace the round command and option? → A: `mg_ledger round ...` becomes
  `mg_ledger plan-block ...` (same sub-commands `bootstrap` and `amend`; `backlog` is already taken by the backlog
  view command) and `extend --round N` becomes `extend --block N`; the ledger key read stays `roundN` (data).
- Q: Does an old spelling print a warning? → A: No. Output must stay byte-identical for scripts and tests; only
  `--help`/usage text marks the old spelling as an alias.
- Q: How long do the old spellings stay? → A: Until a later feature removes them on an owner decision; this feature
  never removes them.
- Q: What if the backlog view has no row for a recorded feature that bind or the generator needs? → A: The lookup
  falls back to today's dated plan file for that feature only; the fallback reader is listed as a kept `dated-path`
  line owned by MG-1195, and results stay identical (FR-004).

## User Scenarios & Testing *(mandatory)*

The users are engineers and agents who run `mg_ledger` and `mg_evidence` every day, scripts and CTest tests that call
them with today's command words, and the evidence trail whose recorded outputs must not change.

### User Story 1 - Plain command and option names, old ones still work (Priority: P1)

A person types a command that says what it does (`plan-block` instead of `round`, and `extend --block N` instead of
`extend --round N`); every existing script that uses the old words keeps working with the
same output.

**Why this priority**: commands are what people and agents read and type; breaking a caller would stop the ledger
workflow.

**Independent Test**: for every renamed command or option, the old and new spellings give byte-identical output and
exit codes on the same input; help lists the new name and names the old one as an alias.

**Acceptance Scenarios**:

1. **Given** the current ledger, **When** `mg_ledger validate` runs before and after the change, **Then** the output
   and exit code are identical.
2. **Given** an old command spelling used by a test or script, **When** it runs after the change, **Then** it gives
   the same output and exit code as the new spelling.

---

### User Story 2 - Plan files found from the backlog view (Priority: P1)

`bind` and the plan generator find a feature's plan row in the backlog view (`docs/lab/engineering/backlog/plan.md`)
instead of a round-named plan file, and give the same results for every recorded feature.

**Why this priority**: the round-named plan files are dated records that MG-1195 moves; readers must not depend on
their names.

**Independent Test**: for every feature recorded in the ledger, the bind lookup and the generated plan output are
identical before and after.

**Acceptance Scenarios**:

1. **Given** a recorded feature id, **When** `bind`'s plan lookup runs before and after, **Then** it finds the same
   plan text.
2. **Given** the plan generator, **When** it runs before and after on the current ledger, **Then** its output is byte
   for byte the same; frozen generator records are not rewritten.

---

### User Story 3 - Plain files and comments, recorded outputs unchanged (Priority: P2)

Source files lose round words in their names, comments drop round history and redundant plan ids, and every evidence
entry still writes byte-identical outputs.

**Why this priority**: readability, with the evidence trail untouched.

**Independent Test**: inventory live lines for both folders equal the kept lines; the evidence tests and golden
outputs pass unchanged.

**Acceptance Scenarios**:

1. **Given** the change, **When** the inventory runs, **Then** the live lines of `tools/ledger` and `tools/evidence`
   equal the kept-lines rows not marked `other-meaning`.
2. **Given** the evidence entry tests and the ledger tests, **When** they run after the change, **Then** they pass
   with no expected file changed.

### Edge Cases

- Ledger keys `round6`, `round8` and similar are data: the tool keeps reading them by those keys and never rewrites
  them (`ledger dated round blocks untouched as data`).
- Paths of dated records (`docs/lab/engineering/rounds/...`) stay until MG-1195 moves the records and repoints these
  readers.
- A message or report string written into a recorded file (evidence reports, owner-review, feature-evidence pages)
  keeps its bytes when a recorded output compares it; a message only printed to a person is reworded.
- `roundtrip` (a load-save check), e49's `roundtrip` arm, e02's `round` value and `round-numeric` are other meanings:
  added to the other-meaning list.
- A CTest test name with a round word: unchanged here (MG-1165).
- A feature with a row in both the backlog view and a dated plan file: the lookup keeps today's search order, so the
  same row is found as today (FR-004).
- Usage or error text that a test case matches: kept byte for byte (FR-007).
- An option value equal to a round number (`--round 8`) stays a plain number under the new option name.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The area MUST be every tracked file under `tools/ledger` and `tools/evidence`.
- **FR-002**: Every `mg_ledger` and `mg_evidence` command or option whose name carries a round word MUST get a plain
  name (`round` to `plan-block`, `amend-round6` to `amend-block6`, `extend --round` to `extend --block`); the old spelling MUST stay as an alias with
  identical output and exit codes and no warning, and help MUST list the new name with the old one marked as an alias.
  This feature MUST NOT remove any old spelling.
- **FR-003**: Source files whose names carry a round word (`round.cpp`, `round.h`, `round_amend6.cpp`) MUST be renamed
  with history-preserving moves, and their build listings updated.
- **FR-004**: `bind`'s plan lookup and the ledger's plan reader (the one `validate`, `evidence` and `owner-review` use to
  read plan rows; today it also reads the archived round plans and the Round 8 plan) MUST read plan rows from `docs/lab/engineering/backlog/plan.md`
  (the backlog view); for every feature recorded in the ledger the result MUST be identical to today's. A feature
  with no backlog-view row MUST fall back to its dated plan file, and that reader is listed as a kept `dated-path` line
  (owner MG-1195).
- **FR-005**: Ledger keys, recorded outputs, frozen generator records (such as the Round 6 plan-section file) and
  registration paths MUST NOT change (`mg_ledger registration-unchanged --base <before>` passes); `mg_ledger validate` on the
  current ledger MUST give identical output and exit code before and after.
- **FR-006**: Comments MUST follow MG-1189's comment rules (`contracts/comment-rules.md` of MG-1189): round history
  dropped, MG ids kept, round-prefixed plan ids dropped beside an MG id, else kept as `plan-id`.
- **FR-007**: A string counts as compared when it appears in a committed generated file, in a test's expected file, or
  in a test case's expected-output match (usage and error text included); such strings MUST keep their bytes. Every
  other string is printed only to a person and MUST be reworded.
- **FR-008**: The set of registered CTest names MUST be unchanged (`ctest --preset windows-msvc-release -N`, test-name
  lines sorted).
- **FR-009**: Other-meaning phrases (`roundtrip`, e02's rounding `round` key, `round-numeric`) MUST be added to the
  other-meaning list; test names and dated paths MUST stay and be listed as kept lines with owners MG-1165 and MG-1195.
- **FR-010**: After the change the live lines of the area MUST equal the kept-lines rows not marked `other-meaning`,
  and the touched ratchet rows MUST be lowered with `--lower-ratchet`.

### Key Entities

- **Alias row**: program, old spelling, new spelling.
- **Kept line**: path, line, reason (`persisted`, `ledger-key`, `test-name`, `dated-path`, `other-meaning`, `plan-id`),
  owner.

## Success Criteria *(mandatory)*

- **SC-001**: 0 commands or options a person types carry a round word (counted from `evidence/aliases.tsv` and the
  usage text), and 100% of old spellings still work with identical output.
- **SC-002**: `mg_ledger validate` output on the current ledger identical before and after (0 differing bytes).
- **SC-003**: Bind lookups and generated plan output identical for 100% of recorded features.
- **SC-004**: Test count and names identical; 0 expected files changed.
- **SC-005**: Area live lines reported by `mg_repo_check round-wording --summary` equal the kept-lines rows in
  `evidence/kept-lines.tsv` not marked `other-meaning`.

## Assumptions

- MG-1184's inventory and MG-1185's check and ratchet are merged; MG-1189's comment rules exist.
- `docs/lab/engineering/backlog/plan.md` holds a row for most features the plan lookup needs; the fallback of FR-004
  covers the rest.
