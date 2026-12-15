# Feature Specification: Proof E, one sentence to a kept song through an editable brief

**Feature Branch**: `feat/mg-3602-proof-e`
**Created**: 2026-12-15
**Status**: Draft
**Ledger**: MG-3602 (allocated by the lead at record time).
**Input**: PM brief 2026-12-15 (owner's Thursday target), relayed by the lead. Codex steer d40c4f92a section 2 ("Prove
what the genre words buy", Studio) and section 5 item 4 (E: plain sentence) in STEER.md on steer/codex. MG-3589's spec
Assumptions assign the editable brief to proof E (`specs/3589-mg-3589-studio-ai-verbs/spec.md`, Assumptions: "The
editable brief (Band, Feel, Form, Sound) ... belongs to proof E and is out of scope; Create here sends the sentence as
typed").

## Context

Today the studio's main text box has two ways to make a song from a sentence:
- the offline Create (`src/gui/simple_compose_page.cpp`, `src/shell/simple.cpp`) turns the sentence into local settings
  and the engines write the notes; the AI never writes;
- MG-3589's Create verb sends the sentence as typed to the AI through the MG-3588 route and previews the returned MG
  Chart song as a new unsaved project.

Neither shows the person what the studio understood before notes are written. Codex's steer asks for one editable
brief between the sentence and the notes: Band, Feel, Form and Sound, with what was said, what was inferred and what
is unresolved, and the call cost, before Write. Then the AI writes a chart from the approved brief, chart check (F1,
MG-3593) reads it, the repair loop (F2, MG-3596/MG-3597) fixes located errors, and the person approves the kept song.
Proof E proves this whole path once for "funk" and once for "industrial metal" (steer section 5 item 4), separate from
proof B's exact historical requests.

## Clarifications

### Session 2026-12-15 (lead defaults under the standing rule; see clarify notes below)

- Q: How does a sentence become a brief? → A: Two ways, both ending in the same editable brief. (a) Locally, with no
  call: the studio reads the words it can (genre name, tempo, metre, key, length, instruments) and fills the rest from
  the genre profile's defaults, marked inferred. (b) With one announced interpreter call, after consent and preview:
  the AI returns the brief fields; the studio checks them against the profile and shows them. The person can always
  edit the brief and keep it for reuse.
- Q: Which genres? → A: The profiles that exist as data: funk and industrial metal (the two MG Chart dialects). A
  sentence that names no supported genre leaves the profile unresolved; Write stays disabled until the person picks
  one in the brief (this is choosing a value of the brief, not a preset; no preset list replaces the brief).
- Q: What does the writer call send? → A: The approved brief (all four parts and its lane table), the chart format guide
  of the profile's dialect, and the sentence. Nothing from proof B's historical prompts.
- Q: What is "call cost"? → A: Before each send: the number of calls the step may spend (interpreter 1; writer 1; repair
  up to 2), the outbound bytes of this send, the route's usage guard state, and the announced backend. Estimates are
  shown apart from actual usage after the send.
- Q: What happens offline? → A: With no consented provider, Write offers only the local engines, announced as "offline:
  the local engines write this song, not an AI". The brief still drives tempo, metre, key, sections and lanes. Nothing
  is sent. The person never gets an offline song while believing an AI wrote it.
- Q: When does the repair loop run? → A: When F1 finds errors in the written chart. It uses the same backend, at most 2
  attempts, F2's open-send rule and byte budget; every repair send is previewed and confirmed like the first.
- Q: What is kept, and when is the project saved? → A: The run works on a draft branch of the new project (send records,
  the AI's chart, repair candidates). Only the person's Apply commits the kept chart, with the brief and its hashes, to
  the main line; Cancel adds nothing to it. The draft branch keeps the record of what was sent.
- Q: How is "the brief survives" checked? → A: After the chart is built, the studio compares the built song with the
  brief: tempo, metre map, key, section names and bar counts, and lanes (each brief lane present with its role and kit
  or instrument). Every mismatch is shown beside Apply; it does not block Apply (the person decides) but it is recorded.

- Q: In what form does the AI return a brief? → A: One JSON object with schema `mg.brief/1` holding the Brief v1
  fields (FR-002), and nothing else in the reply. Prose, a chart, extra text or a field of the wrong type is refused
  (`brief.reply_invalid`), shown, nothing kept, no resend.
- Q: Which lanes and kits can a brief name? → A: The profile's dialect fixes them: brief lanes are chosen from the
  dialect's lane table (codes such as KICK or GTL), and the kit reference names the dialect's kit (its drum names and
  lane routing). A lane or kit outside the profile is unresolved. Key is compared as the chart's scale (pitch classes);
  tuning has no place in a chart, so it is recorded and shown as "not checked".
- Q: Can the interpreter, writer and repair sends use different backends? → A: No. One run uses one backend from the
  first send to the last; choosing another backend is the person's choice and starts a new run record.
- Q: What if the local engines cannot honour a brief value offline? → A: The offline song is still previewed, labelled
  offline, with every value it did not honour shown as a brief mismatch (FR-014); it is not refused.
- Q: How is the flow tested without a window? → A: The brief, write and repair steps are a Qt-free flow driven by a
  transport interface; core tests feed captured replies and check records, refusals and the brief comparison; one
  offscreen window test drives the main text box through Brief, Write and Apply with a captured transport.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Sentence to editable brief (Priority: P1)

The person types "a funk song at 104 BPM with a slap bass and a long horn break" and presses Brief. The studio shows
the brief: Band (lanes and roles), Feel (tempo, metre, groove, key), Form (sections and bars) and Sound (kit and
instruments). Each value is marked as said, inferred or unresolved. The person edits values and keeps the brief.

**Why this priority**: The brief is the new step; without it nothing else in proof E exists.

**Independent Test**: Offline, the local brief of a fixed sentence has the said values marked explicit, the rest
inferred from the funk profile, and nothing sent. With a captured interpreter reply, the same fields come from the
reply, checked against the profile, after a preview and consent.

**Acceptance Scenarios**:

1. **Given** no consented provider, **When** the person presses Brief, **Then** a local brief appears with tempo 104
   explicit, the funk profile named with its version, the rest inferred, the cost "0 calls", and nothing is sent.
2. **Given** a consented backend, **When** the person asks for an AI brief, **Then** the outbound text and the cost (1
   call) are shown first; only on confirm is one request sent; the reply's fields are shown with their marks.
3. **Given** an interpreter reply with a value the profile cannot play (a lane outside its range, an unknown kit),
   **Then** that value is shown as unresolved with the reason and Write is disabled until the person resolves it.
4. **Given** a brief, **When** the person edits Feel's tempo and keeps it, **Then** the kept brief has the edited value
   marked explicit, a new hash, and the old brief stays as it was.

---

### User Story 2 - Brief to a checked, repaired chart (Priority: P1)

The person presses Write on an approved brief. The studio shows the outbound text and cost, sends one writer request,
reads the returned chart, runs chart check and, on errors, the repair loop, and shows the kept song as a preview with
the brief comparison.

**Why this priority**: This is the proof: one sentence through the AI's notes to a song the person can approve.

**Independent Test**: With captured replies: a clean chart gives a preview with no repair; a chart with one range error
gives one repair send and a repaired preview; an uncertain writer send ends with nothing kept and no resend.

**Acceptance Scenarios**:

1. **Given** an approved funk brief and a consented backend, **When** Write is confirmed, **Then** exactly one writer
   request holding the brief and the funk format guide is sent, and a clean reply becomes the kept chart on the run's
   draft branch, with chart check results and the brief comparison shown.
2. **Given** a reply with chart check errors, **When** it arrives, **Then** the repair loop runs on it (each repair send
   previewed and confirmed), and the last valid candidate is kept; the record lists every send.
3. **Given** an uncertain or cancelled writer send, **Then** nothing is kept, nothing is resent, and Write stays refused
   until the person closes the open send (F2's rule).
4. **Given** the kept song, **Then** its notes are the AI's chart as built; no engine rewrote them.

---

### User Story 3 - The person approves, or the studio falls back offline, announced (Priority: P1)

The person reviews the preview and presses Apply, which commits the song to the main line; or Cancel, which adds nothing there. Without a
consented backend, Write uses the local engines and says so.

**Why this priority**: Person-only approval and an announced fallback are owner rules for every AI path.

**Independent Test**: Apply on the preview saves one project whose head is the kept chart with the brief recorded;
Cancel adds no main-line version; with no provider, Write produces an offline song labelled offline, from the same brief.

**Acceptance Scenarios**:

1. **Given** a preview, **When** the person presses Apply, **Then** the project's main line gets one version holding the
   kept chart text byte for byte with AI-written notes, the person's approval, the brief and its hashes.
2. **Given** a preview, **When** Cancel is pressed, **Then** the main line gets no version; the draft branch keeps
   the send records.
3. **Given** no consented provider, **When** Write is pressed, **Then** the studio announces the offline fallback,
   sends nothing, and previews a local-engine song whose tempo, metre, key, sections and lanes follow the brief.
4. **Given** a send fails for a consented backend, **Then** the studio never switches to another backend or to offline
   by itself; it shows the failure and offers the person the choices.

### Edge Cases

- A sentence over the MG-3589 sentence limit (4000 characters) or empty: refused before any brief.
- A sentence naming two genres: the profile is unresolved; the person picks one.
- An interpreter reply that is not a `mg.brief/1` object (prose, a chart, extra text): refused `brief.reply_invalid`,
  shown, nothing kept, no resend.
- A writer request over the route limit: refused before sending (MG-3589 FR-004).
- A chart whose build differs from the brief (tempo, a missing lane): shown beside Apply and recorded.
- A writer reply that is a fragment, not a whole song: shown with the reader's diagnostics, the repair loop does not
  run (it repairs located errors in blocks of a whole chart), nothing kept.
- The person declines a repair send's preview: the loop stops, the run ends `declined` with the last chart and its
  chart check errors shown; Apply stays disabled while chart check has errors.
- An interpreter reply over 64 KiB: refused `brief.reply_invalid` as too large, nothing kept, no resend.
- The person edits the brief after a preview: the preview stays but Apply is refused as stale for that brief; Write again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The main text box MUST offer Brief and Write on one sentence (1..4000 characters); no preset selection
  replaces the brief.
- **FR-002**: A brief MUST hold Brief v1 (steer d40c4f92a section 2): sentence, intent, profile id and version,
  explicit, inferred and unresolved values, tempo, metre map, key, tuning, sections, lanes (id, role, range,
  articulations), groove, checks, kit reference and locks; grouped for the person as Band, Feel, Form and Sound. Lanes
  and the kit come from the profile's dialect; others are unresolved. Locks name lanes the writer must leave empty.
  Every field is editable from the keyboard, and the explicit/inferred/unresolved mark is shown as text, not only colour.
- **FR-003**: The local brief MUST be built without any send from the words the studio can read and the profile's
  defaults, marking each value explicit or inferred.
- **FR-004**: The AI brief MUST cost exactly one interpreter send, after consent and a preview of the outbound text and
  cost; its reply (at most 64 KiB) MUST be checked against the profile, and values the profile cannot play MUST be
  unresolved.
- **FR-005**: Write MUST be refused while the brief has unresolved values or no profile.
- **FR-006**: A kept brief MUST be immutable and hashed; saving it MUST also save the profile data, the system text,
  template, format guide and effective request it produced, by hash. Editing makes a new brief.
- **FR-007**: The writer request MUST hold the approved brief, the profile's chart format guide and the sentence, and be
  sent once after consent and a preview of the outbound text and cost.
- **FR-008**: The writer reply MUST be read as MG Chart text in the profile's dialect and checked with chart check (F1)
  as F1 defines; the result is shown.
- **FR-009**: When chart check finds errors, the studio MUST run the F2 repair loop on the reply with the same backend:
  at most 2 attempts, F2's open-send rule, F2's byte budget; each repair send previewed and confirmed.
  When errors remain after the loop (or the person declines a repair send), nothing is kept and Apply stays disabled.
- **FR-010**: An uncertain or cancelled send MUST never be resent; Write and Brief MUST refuse while F2's open-send rule
  holds, until the person closes it.
- **FR-011**: The studio MUST never switch backend, provider or to offline by itself; any failure is shown and the
  person chooses.
- **FR-012**: The run MUST work on a draft branch of the new project: its send records are written there before and
  after each send (Round 3: saved before the request), the AI's chart and repairs stay there as candidates, and the
  project's main line gets no version until the person's Apply, which commits the kept chart with the brief, its hashes,
  the chart check results and the run record (as MG-3589 FR-017). Cancel adds nothing to the main line.
- **FR-013**: The kept song's notes MUST be the AI's chart as built; engines MUST never write over them (MG-3573).
- **FR-014**: Before Apply, the studio MUST compare the built song with the brief (tempo, metre map, key, section names
  and bars, lanes with role and kit or instrument, locked lanes empty) and show and record every mismatch.
- **FR-015**: With no consented provider, Write MUST use the local engines from the brief, announce it, send nothing,
  and label the result offline.
- **FR-016**: The brief, Write and repair steps MUST be Qt-free and driven through a transport the window supplies, so
  tests feed captured or mock replies only; a mock is never reported as a real model.
- **FR-017**: One run MUST use one backend for every send (interpreter, writer, repairs); another backend starts a new
  run only on the person's choice.

### Key Entities

- **Brief** (Brief v1): FR-002's fields, its hash, its parent brief (when edited) and its profile id and version.
- **Profile**: genre data (dialect, lanes, ranges, kits, defaults, format guide, version); data, not code.
- **Run record**: the sends (interpreter, writer, repairs) with hashes, sizes, statuses, the backend and its version,
  the cost shown and actual usage; the chart check results; the brief comparison.
- **Kept song**: the last valid chart candidate on the run's draft branch, with its run record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the two proof sentences (funk, industrial metal), the flow reaches a preview in 2 calls when the
  chart is clean and at most 4 when it is repaired, counting every attempt.
- **SC-002**: 0 sends happen without a preview and consent; 0 resends of uncertain or cancelled sends; 0 automatic
  backend switches.
- **SC-003**: In every test run the preview's song matches the brief on tempo, metre, key, sections and lanes, or every
  mismatch is shown and recorded (0 unshown mismatches).
- **SC-004**: 0 main-line versions without the person's Apply; Cancel adds 0 main-line versions (send records stay
  on the draft branch).
- **SC-005**: With no provider, the offline song follows the brief on tempo, metre, key, sections and lanes and is
  labelled offline in 100% of runs.

## Assumptions

- The two proof sentences are "a funk song at 104 BPM with a slap bass and a long horn break" and "an industrial metal
  song at 140 BPM in drop D with a half-time bridge"; the captured replies in tests use these two.

- The MG-3588 route (consent, preview, guard, call record) and MG-3589's Create preview and Apply are reused; the API
  and LM Studio paths stay as they are and are not part of this proof.
- Proof E's live sends (steer: 4 of the 24) are run by the lead under the owner's budget; this feature is tested with
  captured replies only.
- Quick Draft (one call that both interprets and writes) is not built; the owner decides later whether it becomes the
  default.
- The kit check compares the brief's kit reference with the song's lane kit names; rendering is not part of this proof.
