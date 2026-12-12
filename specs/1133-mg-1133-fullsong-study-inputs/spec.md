# Feature Specification: FS-B fullsong study inputs

**Feature Branch**: `feat/mg-1127-1133-gen` (spec folder `specs/1133-mg-1133-fullsong-study-inputs`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1133 (allocated pending in cdfd64b74 / 506f14967, Round 8 wave 4, group G18; round8-plan.md "MG-1133 — FS-B
fullsong study inputs"). Scope as allocated: "FS-B (research hand-off b9-fullsong-route-handoff.md): fullsong takes a brief
and seed input, a form, a tool-turn bound and matched prompts, so the study's fullsong arms are comparable with aisong.
Size M-L (cycle-time rule 7 applies at specify)." Acceptance as allocated: "on the mock adapter: brief, seed, form,
tool-turn bound and prompt template are read from the inputs and recorded; the tool-turn bound stops the loop at the
bound; matched prompts are byte-identical to the aisong arm's for the same brief; no provider call; the feature's spec
names the tests for each." Research hand-off b9 items C4 (brief and seed), C5 (form and tool-turn bound) and C7 (matched
prompts); route facts b9 R6, R7, R8, R11, R12. Predecessors: MG-1127 (FS-A: strict options, mock window scripts, real-input
W, song cap; same branch), MG-1078, MG-1079. Followed by MG-1134 (FS-C records and resume), MG-1144 (FS-D one validation
call, P+ arm) and the GEN route ids MG-1145..1147/1152, which use this feature's bound and prompt constants.

## Clarifications

### Session 2026-12-11

- Q: Which exit code does a bad brief file give, given that fullsong already uses 7 for the GEN cap refusal? → A: 4 (input
  error, as aisong's unreadable prompt set); option errors stay 2. Every "exits 4" for a brief refusal reads "exits 4".
- Q: How is `brief_hash` made comparable with the aisong arm? → A: it is the aisong brief hash of the brief's `prompt`,
  `genre`, `tempo` and `duration_seconds` (optional brief field, 2..1200, default 300, the study length); the aisong arm
  given the same prompt, genre, tempo and `--duration` records the same hash. The matched-prompt test compares the hash and
  the prompt bytes inside each arm's requests, using the aisong dry-run request (no send).
- Q: What does the brief's `genre` choose? → A: a known genre profile id (aisong's rule) that is also a preset; it replaces
  the preset and clears its role, tempo and key defaults; with no `form` the preset form is used.
- Q: What are the exact matched check sentences? → A: shared: "Before answering: draft the window, check the draft against
  the rules above, fix the problems you find, then give the final answer." T only: "Tools are offered: window_check_draft
  runs the same validation as the final answer and measures metrics; the evaluation and score tools show the song you are
  writing against." Both frozen; a change is a new MG id.
- Q: Does a brief run need its file to stay unchanged during the run? → A: the file is read once at start, hashed, and its
  bytes copied to `--out/brief.json`; later changes to the source file have no effect.

## User Scenarios & Testing *(mandatory)*

The users are the research lead, who must run the 400 USD tools study's fullsong arms on a set of briefs (not one fixed
song) with a frozen tool-turn bound and prompts that differ between the arms only by the tools, and the engineering lead,
who must show that both arms and the aisong arm receive the same brief bytes. Today every fullsong run composes the
MG-060 reference song with a system prompt that hard-codes "progressive trance study in D minor at 128 BPM" (b9 R6), the
form is fixed (R7), the tool loop always allows 8 requests per attempt outside the GEN route (R8), and `--check-draft yes`
gives each arm a different instruction text (R11).

### User Story 1 - A brief file and a seed choose the song (Priority: P1)

The research lead runs `fullsong --brief-file B --brief-sha256 H --brief-id ID --seed N`. The brief is an aisong brief
(the same prompt text, genre and tempo fields aisong reads) plus optional fullsong form fields (key, form, roles, title).
It is read once, checked against its hash, and becomes the song the workflow composes and the text both arms see.

**Why this priority**: a study on one fixed song is one brief (b2 risk 8); every other study input hangs off the brief.

**Independent Test**: `fullsong.fsb_brief` (tests/qt/fs/fsb_inputs.cpp slot `brief`): two planted briefs give different
skeletons and different system text naming the brief's key and tempo; the same brief and seed twice give identical
skeleton and request hashes; every refusal case exits 4 with nothing written and spy 0; `result.json` records brief id,
sha256, brief hash and seed.

**Acceptance Scenarios**:

1. **Given** a valid brief file with key `A:minor`, tempo 96 and its sha256, **When** a mock run ends, **Then** every
   window's system text names "A minor" and "96 BPM" (never "D minor at 128 BPM"), contains the brief's prompt text
   byte for byte, and `result.json` carries `brief.id`, `brief.sha256`, `brief.brief_hash` and `seed`.
2. **Given** the same brief and seed twice, **When** both mock runs end, **Then** the request hashes and the final song
   hash are equal; **Given** another seed, **Then** the skeleton differs.
3. **Given** a missing file, a sha256 mismatch, an unknown key, a wrong type, a tempo outside 40..200, an unknown genre
   or role, or a malformed key, **When** the run starts, **Then** it exits 4 before anything is written to `--out` and
   nothing is built or sent.
4. **Given** `--brief-file` without `--brief-sha256`, `--brief-id` or `--seed` (or one of them without `--brief-file`),
   **When** the run starts, **Then** it exits 2.
5. **Given** no brief option, **When** a mock run ends, **Then** requests and song are byte-identical to MG-1127's
   defaults-identity golden.

---

### User Story 2 - The tool-turn bound stops every T attempt at N requests (Priority: P1)

`--tool-turns N` (1..32, default 8 = today) bounds the requests of one T attempt, on the GEN route and on the plain
`tool_use` route alike; it is recorded in `result.json` and in the dry run, and the dry run's W follows it.

**Independent Test**: `fullsong.fsb_tool_turns`: a mock T run with `--tool-turns 2` and `window_loop` sends exactly 2
requests per attempt and stops the attempt (`tool.loop_limit`); the dry run's T cell requests equal (repairs+1) x
(critique+1) x 2; `--tool-turns 2` with `plan_only` exits 2.

**Acceptance Scenarios**:

1. **Given** variant `tool_use`, `--tool-turns 2`, `--repairs 0` and `window_loop` on one window, **When** the run ends,
   **Then** the adapter got exactly 2 requests and the window failed with the loop limit.
2. **Given** a dry run with `--tool-turns 2` and the same with 4, **When** compared, **Then** W(2) < W(4) and each cell's
   requests use the bound.
3. **Given** `--tool-turns 0`, `33`, `x`, or any value with `--variant plan_only`, **When** the run starts, **Then** it
   exits 2.

---

### User Story 3 - The brief's form is the song's form (Priority: P2)

The brief's `form`, `roles` and preset choose the tracks, bars and sections, so research picks the ladder forms (160 bars
with 7 tracks; 3 sections of 64 bars; 4 tracks) through the brief set, not a new flag.

**Independent Test**: `fullsong.fsb_form`: offline runs of three planted ladder briefs give the planned track count, bar
count and section count, every window within its section and 0 notes outside their window; `result.json` records
`form` {tracks, bars, sections, windows}.

**Acceptance Scenarios**:

1. **Given** the three ladder briefs, **When** each offline run ends, **Then** `form.tracks`, `form.bars` and
   `form.sections` equal the brief's plan and `report.notes_outside_section` is 0.

---

### User Story 4 - Matched prompts: the arms differ only by the tools and one recorded sentence (Priority: P1)

With a brief (study mode), the instruction text is built from two constants: a shared check sentence given to both arms
when `--check-draft yes`, and one T-only sentence. Both are quoted in `result.json` (`instruction_shared`,
`instruction_tools_only`). The brief's prompt text reaches the fullsong arms byte for byte as it reaches the aisong arm.

**Independent Test**: `fullsong.fsb_matched_prompts`: (a) a mock P run and a mock T run with the same brief, seed and
settings: after removing the `tools` list and the recorded T-only sentence, the first request of each attempt is
byte-equal window by window; (b) a planted one-character change of the T system text breaks (a); (c) the aisong dry run
(no send) of the same prompt and `--duration` records the same `brief_hash` as both fullsong runs, and every fullsong
request carries the prompt bytes unchanged.

**Acceptance Scenarios**:

1. **Given** study mode with `--check-draft yes`, **When** P and T mock runs end, **Then** P's first requests equal T's
   first requests per attempt once `tools` and the T-only sentence are removed.
2. **Given** study mode with `--check-draft no`, **Then** neither arm carries either sentence, and the first requests are
   equal once `tools` is removed.
3. **Given** the brief's prompt text and duration, **When** the aisong dry run and the fullsong mock runs end, **Then**
   all record the same `brief_hash` and every fullsong request carries the prompt text byte-identical.
4. **Given** no brief (legacy mode), **Then** `--check-draft` keeps today's two texts unchanged (defaults identity).

### Edge Cases

- A brief whose form gives a section length that is not a multiple of 8 bars: the last window of the section is shorter
  (the existing window split); no note may fall outside its window.
- A brief prompt with characters that need JSON escaping: carried byte-identical in the system text (the request
  serializer escapes it; the bytes compared are the decoded text).
- A brief with only `prompt`: every other field takes the MG-060 reference value (preset progressive_trance, D minor,
  128 BPM, 7 roles), so only the prompt line and seed differ from the reference song.
- `--seed` above 2^53-1 or not decimal: exit 2.
- The GEN route (`--tool-subset gen-t`, MG-1145) keeps its census and caps; `--tool-turns` there keeps its meaning.
- A dry run with a brief: W is priced from the brief's real requests (MG-1127 FR-003), and the brief is validated first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `fullsong` MUST accept `--brief-file PATH --brief-sha256 HEX --brief-id ID --seed N` together (all four or
  none, else exit 2); `--brief-id` follows aisong's rule (letters, digits, `_`, `-`, at most 64); `--seed` is decimal
  0..9007199254740991.
- **FR-002**: The brief file MUST be one JSON object with schema `mg.fullsong.brief/1`, required `prompt` (1..4000 bytes,
  the aisong brief prompt), optional `genre` (a known genre profile id that is also a preset), `tempo` (40..200), `key` (`NOTE[:scale]`), `form` (a
  form template id or `label:bars,...`), `roles` (1..16 known role names, no repeats) and `title` (1..120 bytes) and `duration_seconds` (2..1200, default 300); any other key, a wrong
  type, an out-of-range value, a missing file or a sha256 mismatch MUST exit 4 before anything is written to `--out`,
  built or sent.
- **FR-003**: The song request MUST start from the MG-060 reference request and take each field the brief gives (genre
  replaces the preset and clears its role, tempo and key defaults, as the `song.compose_draft` tool does) plus the seed;
  the workflow and the harness's window list and system text MUST use that one request.
- **FR-004**: In study mode (a brief given) the window system text MUST be built from the request and its composition
  (preset name, key, tempo, meter, track names, section, bars, ticks) and include the line `Brief: <prompt>` with the
  prompt bytes unchanged; without a brief it MUST be byte-identical to today.
- **FR-005**: `--tool-turns N` (1..32, default 8) MUST set the tool loop's per-attempt request bound on every `tool_use`
  run (GEN or not), MUST be refused (exit 2) with `plan_only` or `offline`, and MUST be recorded as `tool_turns` in
  `result.json` and as the dry run's `iteration_bound`.
- **FR-006**: In study mode `--check-draft yes` MUST add the shared check sentence (Clarifications) to both arms and the
  T-only sentence to T only; `result.json` MUST quote both
  (`instruction_shared`, `instruction_tools_only`, empty when `--check-draft no`); without a brief `--check-draft` keeps
  today's texts.
- **FR-007**: `result.json` MUST record `brief` {`id`, `sha256`, `brief_hash` (aisong's brief hash of the same prompt,
  genre, tempo and duration_seconds), `path`}, `seed`, `form` {`tracks`, `bars`, `sections`, `windows`}, `tool_turns`, and
  `final_turn_without_tools` (false on fullsong); the brief copy `brief.json` MUST be written to `--out` before the first
  request.
- **FR-008**: With none of the new options the fullsong requests and song MUST stay byte-identical to MG-1127's golden.
- **FR-009**: Tests MUST use mock adapters, planted briefs and temporary folders only (no key file, no provider, no
  transport).

### Key Entities

- **Study brief**: the aisong brief fields plus fullsong form fields; identified by `--brief-id`, pinned by sha256.
- **Study mode**: a fullsong run with a brief; enables request-built system text and the matched check sentences.
- **Tool-turn bound**: requests per T attempt.
- **Matched-prompt constants**: the shared check sentence and the T-only sentence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of brief refusal cases exit 4 with nothing written and nothing sent (US1).
- **SC-002**: Same brief and seed: 2 of 2 runs give equal request and song hashes (US1).
- **SC-003**: With bound N, 0 T attempts send more than N requests (US2).
- **SC-004**: The three ladder briefs give their planned tracks, bars and sections with 0 notes outside a window (US3).
- **SC-005**: Matched-prompt comparison passes on every window of both test briefs, and the planted change fails it
  (US4); the defaults-identity golden still matches (FR-008).

## Assumptions

- `--context chords|none` (b9 C7, a chord summary for both arms) is split out of this feature under cycle-time rule 7
  (the feature is M-L); it needs its own id. Until then both arms get no chord summary, as today; tools may read chords
  in T (b9 R12 stays a documented asymmetry).
- The GEN route keeps `--tool-subset gen-t` as the T-arm selector (MG-1145's stand-in is adopted as the selector; no
  rename).
- The F16 synthetic form of MG-1147/1152 stays their own stand-in; this feature does not change it.
- The checkpoint settings line and kept `.mid` are MG-1134's.
- MG-1101's final turn stays off on fullsong (recorded false); research pins it per study.
