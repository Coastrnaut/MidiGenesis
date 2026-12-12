# Feature Specification: Statistics-only content scope for remote role tools

**Feature Branch**: `1227-mg-1227-statistics-only-content-scope-for-remote-role-tools` (spec directory; work happens on the
group branch `feat/mg-1227-1254-provider-audit`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: Ledger MG-1227 (owner 2026-12-11 22:07 EST via PM, "Allocate as backlog now (Recommended)"; started in group
G-D on 2026-12-12): "A musician starting a tool-using remote role task can choose a content scope \"statistics only\";
then song.notes is not offered (or returns no note events) and the privacy summary says so." Source group PG-03 (AI
privacy). Nearest features: MG-611 (role tool sets), MG-660, MG-591 (privacy summary), MG-488 (context minimization).

## Context

A role task that uses tools can read the song through its read tools. One of them, `song.notes`, returns the literal
note events (pitch, onset, duration, velocity) of a bar range. Every other read tool returns summaries or statistics
(counts, ranges, harmony, sections, metrics). A person who is willing to share statistics about the song with a remote
model but not the notes themselves has no way to say so today: the only choices are to run the role with all its tools
or without tools. This feature adds a per-task content scope with two values: "literal notes" (today's behaviour, the
default) and "statistics only".

## Clarifications

### Session 2026-12-12

Resolved autonomously with reversible documented defaults (owner standing rule: work autonomously; no questions held).

- Q: Which tools are withheld? → A: `song.notes` (the note events), `song.plan` (the plan text holds patched notes and
  theme pitches), `song.motifs` (scale degrees and durations) and `song.propose` (it takes the complete score, which a
  model without the notes cannot write, and its answer would confirm a guessed score). The tools that may be used are a named list, and every
  tool outside it is refused, so a tool added later is withheld until someone checks it (third review, 2026-12-12). (First version: `song.notes` only; corrected by the reviews of 2026-12-12.)
- Q: Can a model work out a note by asking an offered tool many times with different guesses? → A: It must not. The
  draft check and the propose tool therefore look at a copy of the song without its notes: two songs that differ only
  in their notes always get the same answer. They say whether the change is accepted, which tracks and bars it
  addresses, and in general words what is wrong. Conflicts with locked notes are left to the review, which checks the
  change against the whole song before the person sees it (review finding, 2026-12-12).
- Q: What about texts a person typed, and hashes? → A: A version reason can name a note, and a revision token holds the
  score's content hash, which would confirm a guessed score. `song.history` and `song.read` leave both out in this mode.
- Q: Can a model still propose a change? → A: In a composer session yes, as an MGL patch through `song.propose_change`. A
  complete plan is refused there: the model cannot see the current plan, so a new one could replace the person's song
  without the model knowing what it overwrites. A plan can still be checked.
- Q: A patch names a theme or a harmony. Does the model get those names? → A: No. A person can type notes into a name.
  `song.summary` lists neutral handles instead (`theme_1`, `harmony_1`), and a patch uses them. The program puts the
  real names back before the change is checked and staged. Any other theme or harmony name is refused.
- Q: And in `studio role run`? → A: In `studio role run` no: `song.propose` is withheld, and the role's instructions say so and ask
  for a description of the change instead. An MGL-patch propose tool for the workspace would be a new tool; not added here.
- Q: How is a `song.notes` call refused under statistics only? → A: The tool is not offered, so a call to it is a call
  to a tool that was not offered; the strict tool loop already refuses such a call (code `tool.unknown`): no handler of
  that turn runs, no note event is returned and the loop stops. No new refusal path is invented.
- Q: Where can the person choose the scope? → A: On the role tool policy of a composer session (session binding), on
  the workspace binding used by the studio, and on the studio command `studio role run` with
  `--content-scope literal-notes|statistics-only` (default `literal-notes`). The result reports `content_scope`.
- Q: Where does a person set it for the whole studio? → A: In the AI settings page, the Models panel and the Connect
  Claude dialog, as one saved setting with the other provider settings. It is off unless the person turns it on. A
  stored value the program does not know counts as "statistics only", the safer reading. (Connect work, 2026-12-12.)
- Q: What must the person see before the first request? → A: The privacy sentence of the chosen mode, in the consent
  dialog and in the Connect Claude dialog, where they say yes. Consent for statistics only never allows notes: turning
  the setting off later asks again. Consent given for notes also covers statistics only. Withdrawing consent ends both.
- Q: Do the composer session's own prompts respect the mode? → A: Yes. They hold summaries, findings, chords and
  ranges, not notes; the one place that quoted the plan (the independent critic) no longer does so in this mode.
- Q: What if a role needs something that is withheld? → A: The session's status line and log name the roles and the
  tools they work without, and each role's instructions say it too.
- Q: And routes that work by sending the music itself? → A: The context actions on selected music and the S5a critique
  of a plan. The context actions are refused in this mode, with the reason and nothing sent. `studio critique s5a` takes
  `--content-scope` and then sends its facts without the plan text.
- Q: What does the privacy summary say? → A: With statistics only, one extra statement (id `content_scope`) says that
  role tools share statistics only and that note events are not offered. With the default scope the summary is byte
  for byte what it is today.
- Q: Does the scope change the musical summary sent with every request? → A: No. The musical summary
  (minimalScoreContext) already holds statistics only (counts and ranges, no note events); the scope governs the tools.
- Q: Does any other tool return the score's notes? → A: Yes, the workspace binding's `song.read` returns the full
  canonical score when its optional parameter `include_score` is set. Under statistics only that parameter is not
  offered (and is dropped if it ever reaches the handler); `song.read` itself stays offered (implementation finding,
  2026-12-12).
- Q: Is the chosen scope visible after the run (observability)? → A: Yes, in the run's result (`content_scope` and the
  reduced `tools_offered` count); the refused call appears in the tool-loop events as an unknown tool. No new stored
  record is added (the scope is a per-task setting).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run a role task without sharing note events (Priority: P1)

A musician starts a tool-using role task on a remote provider and chooses the content scope "statistics only". The
model is offered the role's tools except the withheld ones (`song.notes`, `song.plan`, `song.motifs`, `song.propose`);
if the model still asks for `song.notes`, the call is refused and
no note events reach it.

**Why this priority**: This is the privacy guarantee the feature exists for.

**Independent Test**: With a mock provider that records the tool list of every request, run a role task with
statistics only: no recorded request lists `song.notes`. With a scripted mock that calls `song.notes`, the loop refuses
the call and no tool result contains note events.

**Acceptance Scenarios**:

1. **Given** a role whose tool set includes `song.notes` and the scope statistics only, **When** the role task sends
   its first request to the mock provider, **Then** the recorded tool list has none of the withheld tools and keeps every
   other tool of the role.
2. **Given** the scope statistics only and a scripted mock that calls `song.notes`, **When** the tool loop handles that
   call, **Then** the loop refuses it (`tool.unknown`), no handler runs, no tool result holds a note event, and nothing
   is resent.
3. **Given** `studio role run` with `--content-scope statistics-only` and a mock provider, **When** it runs, **Then** the
   result reports `content_scope: statistics_only` and the tools offered exclude the withheld ones.
4. **Given** statistics only and a song with the theme C5 E5 G5 R, **When** a model sends many drafts with different
   themes and rhythms, or transposes the melody by every step from -127 to 127, **Then** every well-formed draft of one
   kind gets the same answer, whether or not a guess is right, and the answer names no plan path, note id or pitch.
5. **Given** a version whose reason names a note, **When** the model reads the history in this mode, **Then** the reason
   and the revision token are not in the answer.

---

### User Story 2 - See the scope before sending (Priority: P2)

Before anything is sent, the privacy summary ("what is sent and to whom") states that role tools share statistics only.

**Why this priority**: The person must be able to check what the setting does before consenting.

**Independent Test**: Build the privacy summary for a Claude provider with statistics only and compare its text to a
golden; build it with the default scope and compare it to today's text.

**Acceptance Scenarios**:

1. **Given** statistics only, **When** the summary is built, **Then** it holds a `content_scope` statement whose text
   equals the golden sentence.
2. **Given** the default scope, **When** the summary is built, **Then** it has no `content_scope` statement and its
   text equals today's text.

---

### User Story 3 - Default behaviour unchanged (Priority: P1)

A musician who does not choose a scope gets literal notes, exactly as today.

**Independent Test**: The existing role tool set goldens and tests pass unchanged; the default policy offers
`song.notes` to every role that lists it.

**Acceptance Scenarios**:

1. **Given** the default policy, **When** the role's tools are built, **Then** `song.notes` is offered to every role
   whose set lists it and the offered list equals today's list.

### Edge Cases

- A role whose set does not list `song.notes` (analysis roles without it, offline roles): the scope changes nothing.
- An unknown scope name on the command line is a usage error (exit 2, `studio.usage.content_scope`); nothing is sent.
- `--dry-run` with statistics only reports the reduced tool count and sends nothing.
- A provider that never asks for a tool: the scope only changes the offered list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer a content scope with exactly two values, `literal_notes` (default) and
  `statistics_only`, for tool-using role tasks.
- **FR-021**: With `statistics_only`, only the tools on the named list MUST be offered or run. A tool on neither the
  allowed nor the withheld list MUST be refused in both bindings, and a check MUST fail when a role lists one.
- **FR-022**: With `statistics_only`, `song.propose_change` MUST refuse a complete plan with the same words for every plan.
- **FR-023**: With `statistics_only`, `song.summary` MUST list a handle per theme and per harmony of the plan (with the
  tracks of a theme and the number of bars and the sections of a harmony), and patches MUST use these handles. No
  answer may hold the real name.
- **FR-002**: With `statistics_only`, the tool list of every request of the role task MUST NOT contain
  `song.notes`, `song.plan`, `song.motifs` or `song.propose` (nor `song.read`'s `include_score` parameter), in both the session binding
  and the workspace binding; every other tool of the role's set is offered as before.
- **FR-003**: With `statistics_only`, a call to a withheld tool from the model MUST be refused by the tool loop as a call to a
  tool that was not offered: no handler runs, no note event is returned, the refusal is not resent.
- **FR-004**: The privacy summary MUST carry one statement with id `content_scope` stating the statistics-only scope
  when (and only when) the scope is `statistics_only`.
- **FR-005**: With `literal_notes` (default) the offered tools, the role tool set goldens and the privacy summary text
  MUST be identical to the behaviour before this feature.
- **FR-006**: `studio role run` MUST accept `--content-scope literal-notes|statistics-only` (default `literal-notes`),
  refuse any other value with `studio.usage.content_scope` (exit 2) before anything is sent, and report
  `content_scope` (`literal_notes` | `statistics_only`) in its result, also on `--dry-run`.
- **FR-007**: The scope MUST be enforced where the tool list is built (not only in a user interface), so every route
  that builds the role's tools through the policy or the workspace binding obeys it.
- **FR-008**: The core part stays free of Qt and network code; all tests use mock providers only (no real sends).

- **FR-009**: The run result MUST report the scope and the offered tool count, so the scope can be checked after the run.
- **FR-011**: With `statistics_only`, no request of a role task run through these tools (system text, tool definitions,
  tool results) may carry the pitch, position, length or velocity of a note of the song, including notes written as
  plan patches, nor a theme's pitches or scale degrees. The one exception is the pitch range
  (lowest and highest pitch per track) in `song.summary`, which is a statistic.
- **FR-012**: With `statistics_only`, the answers of the draft check and the propose tool to a change MUST depend only on
  the model's input and on the song without its notes (no notes, theme contents, phrase transforms, patches or motif
  contents). They hold: accepted or not, the tracks and bars addressed, general error text, and a sentence saying what
  was not checked. They MUST NOT hold a plan path, a note id, a pitch of the song, or metrics of the draft.
- **FR-013**: With `statistics_only`, `song.history` and `song.read` MUST leave out typed reasons and revision tokens.
- **FR-014**: With `statistics_only`, a role's instructions MUST say that only statistics are shared and, when no propose
  tool is offered, that a change is described in the answer instead of stored.
- **FR-015**: The studio MUST save the mode with the other provider settings, default literal notes, and MUST read an
  unknown stored value as statistics only. With the default nothing new is stored.
- **FR-016**: The consent dialog and the Connect Claude dialog MUST show the statistics-only sentence before the person
  agrees when the mode is on, and MUST NOT show it when the mode is off.
- **FR-017**: Consent given in statistics-only mode MUST NOT allow a request in literal-notes mode. Consent for literal
  notes covers statistics only. Withdrawing consent MUST end both.
- **FR-018**: A composer session in this mode MUST send no note of the song in any request, its own prompts included, and
  MUST tell the person which roles work without which tools. A session MUST NOT resume under the other mode.
- **FR-019**: A route that can only work by sending music MUST refuse in this mode, say why, and send nothing.
- **FR-020**: `studio critique s5a` MUST accept `--content-scope`; with statistics only its request MUST NOT hold the plan
  text. A change of the setting applies from the next request or session, never to one already sent.
- **FR-010**: The scope MUST apply to every provider kind that runs role tools (Claude, an approved compatible server,
  a local server and mocks); "remote" in the title names the main use, not a restriction.

### Key Entities

- **Content scope**: the per-task choice `literal_notes` | `statistics_only`.
- **Allowed tools**: the tools checked for this mode; every other tool is refused.
- **Withheld tools**: `song.notes`, `song.plan`, `song.motifs` (note material) and `song.propose` (needs the full score).
- **Song without notes**: the copy of the song that the draft check and the propose tool look at in this mode.
- **Privacy statement `content_scope`**: one sentence in the privacy summary, present only for statistics only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of recorded mock requests of a statistics-only role task, the offered tool list has 0
  `song.notes` entries (AC-1).
- **SC-002**: A scripted `song.notes` call under statistics only yields 0 executed handlers and 0 note events in any
  tool result (AC-2).
- **SC-003**: The statistics-only privacy summary text equals its golden; the default summary text is unchanged (AC-3).
- **SC-005** (AC-5): For two songs that differ only in their notes, 100% of the answers to the same list of guesses are
  identical (8 theme guesses, 254 transpositions and 8 other drafts), and every recorded request is free of the planted
  note data, the planted reason and the content hash. With literal notes the same guesses do get different answers.
- **SC-006** (AC-6): The sentence is on screen before the agree button is pressed in both dialogs; the saved setting
  survives a restart; every request of a statistics-only composer session is free of the planted notes, and the same
  session with literal notes is not; a context action sends 0 requests in this mode.
- **SC-004**: All existing role tool goldens and tests pass unchanged with the default scope (AC-4).

## Assumptions

- Tools checked (review finding, 2026-12-12). Withheld: `song.notes` (events), `song.plan` (the MGL text carries PATCH
  notes and theme pitches), `song.motifs` (scale degrees and durations), `song.propose` (full score), `song.read`'s
  `include_score`. Still offered,
  because they return no note events: `song.summary` (per track: count, lowest and highest pitch), `song.sections`,
  `song.harmony` (chords), `song.metrics` (aggregate values), `song.check_draft` and `song.propose_change` (accepted or
  not, tracks and bars, general errors; FR-012), `song.read` without the score and token (revision, track names, counts),
  `song.history` without reasons and tokens. All other registry tools in the sets compute only
  from their arguments or a catalogue and never read the song.
- Questions with different input (review finding, 2026-12-12): `song.metrics` takes a family name and `song.harmony` a bar
  range; their answers are the same fixed values every time, so asking again adds nothing. `song.check_draft` and
  `song.propose_change` take free input and are covered by FR-012. An error in the draft itself (for example a pitch
  name that does not exist) is still named, because it comes from the model's own text.
- Consequence of FR-012: a draft can be accepted here and still be refused by the review, for example because it would
  move a note out of the MIDI range or change a locked note. The answer says so.
- Remaining limit: the pitch range of a track with one or two notes is those notes' pitches, and for such a very short
  track the fixed metric values can narrow down its rhythm.
- Remaining limit: names a person typed for the title, tracks and sections are shared as before, whatever they say. Theme
  and harmony names are not (FR-023).
- The mode is a provider setting of this computer (and a per-task option on the command line). It is not stored in
  songs. A composer session's resume record names it, so that a session cannot continue under the other mode.
- Routes that do not offer the mode because it would change nothing: `critique run` with a role (its request holds only
  finding metrics, bars and tracks); `song create`, `auto run` and `provider send` (they send the person's own text or
  use a mock); the AI song flow's plan request (the person's brief; a repair quotes only the model's own plan).
