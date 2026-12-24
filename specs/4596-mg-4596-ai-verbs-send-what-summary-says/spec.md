# Feature Specification: The AI verbs send what the privacy summary says

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft (WAITING FOR OWNER: FR-003 changes text sent to an AI; FR-005 changes a shown statement)

**Input**: MG-4596 (T1 privacy; decision 446, dialogue B; research R155 rows b23, b128, c22, c21 at fc642405e1; R157 second reader).
"Title and track names go out in the decompiled MGL although the summary says withheld. The AI verbs send the whole song, not a
summary. The s5a critique plan to a local model is left out of the summary." Repairs the privacy summary of MG-2356 (MG-179).

## Words

- **AI verb**: one of the actions on the **AI verbs** tab (and the new-song window) that sends a sentence and the song to an AI and
  gets a changed song back. It runs on the Claude API route or on the Claude Code route.
- **Privacy summary**: the list of "Sent" and "Not sent" statements the person sees before AI work (privacy page and consent).
- **Share title / Share track names**: the person's privacy settings. Both are off by default.
- **Outbound text**: the exact bytes of one request as the provider would receive them.
- **Withheld title**: the text `(title withheld)` in place of the song's title.
- **Role name**: a track named by its role and number (for example `bass 1`), in place of the person's track name. The form is
  `<role> <n>`: n counts from 1 per role in track order, so a lone bass track is `bass 1` and the second bass track is `bass 2`
  (exactly as `songTrackAliases` of MG-611 names them, include/midigenesis/ai/privacy.h:77-80).
- **Comments in a chart text**: lines the person wrote as comments inside a chart text. They are the person's own words and are sent
  as typed; they are not searched for names (Clarifications).

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- The AI verbs put the song in the request as MGL text made by the decompiler (src/ai/verbs.cpp:511-518, used at :630). The
  decompiler copies the song title (src/mgl/decompiler.cpp:101). The track names are in the MGL and in the locks text
  (verbs.cpp:501).
- Neither route fills the list of track names that the privacy filter renames, and the filter never changes the title (R157), so
  nothing removes the title or the track names.
- The summary says "Sent: a musical summary of the song ..." and "Not sent: the song title" / "Not sent: track names" while both
  settings are off (src/ai/consent/privacy_summary.cpp:52-62).
- The verbs send the whole song: every note as MGL or chart text, with locks, maps and the critique (verbs.cpp:705-716).
- For a local server the summary already names the plan sent by `studio critique s5a` as an exception (privacy_summary.cpp:58-65).
  Whether privacy-security.md says the same is checked in this feature (FR-007).

## Clarifications

### Session 2026-12-24

Lead decisions, recorded as reversible; FR-003 and FR-005 wait for the owner's yes before implement.

- Q: Is the whole song still sent? → A: Yes. The AI must see the song's notes (owner rule). The summary changes, not the send (FR-004).
- Q: Fix the title and track names in the text or in the code? → A: In the code: with the settings off, the request holds the withheld
  title and role names (FR-001, FR-002). This changes text sent to an AI, so it needs the owner's yes (FR-003).
- Q: Does the reply still edit the right tracks after renaming? → A: Yes. Role names map back to the song's tracks before the reply is
  checked and applied; a reply that names an unknown track is refused as today (FR-006).
- Q: Does the Create verb (new song) count? → A: It sends no song, so FR-001/FR-002 have nothing to rename; the brief and sentence are
  the person's own words and are sent as typed (the summary says so). Every verb that sends a song is covered.
- Q: What do the request record and an opted-in transcript keep? → A: The outbound text as sent (with `(title withheld)` and role names);
  the name map is never stored or sent (FR-009).
- Q: What if a track name is also used inside a chart text or a comment? → A: The chart text's own name fields are renamed like the
  MGL ones: its title line (include/midigenesis/mgl/chart.h:258) becomes `(title withheld)` and each lane's `name=` value (chart.h:229)
  becomes the role name. The rest of the chart text, its comments included, is sent as it is today; the summary says comments inside a
  chart text are sent (FR-005, as ai-composer.md:1196 already says). (Reader T1R, 2026-12-24: the earlier wording "the chart text is
  sent as it is today" let the chart title and lane names through and contradicted FR-001/FR-002.)
- Q: Does the summary's "Not sent: file names and locations, author and comment metadata." (privacy_summary.cpp:63) contradict the
  chart comments that are sent? → A: It names the project's author and comment fields, which are not sent, and stays. Because a reader
  could take "comment metadata" to cover chart comments, the FR-005 sentence names the chart comments as sent, and T008 fails when a
  chart comment is sent while no statement says so (reader T1R, 2026-12-24, after research R171/R172).
- Q: Is a track whose name is already a role name (for example "Bass") renamed? → A: No. As in MG-611 (`effectiveTrackAliases`,
  privacy.h:78-79), a role name says nothing private and is left as it is; every other name is replaced.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What I was told is what is sent (Priority: P1)

A person keeps Share title and Share track names off and runs an AI verb on a song called by its real name with named tracks. Today
the request holds the title and the names while the summary says they are not sent. With this feature the request holds neither, and
the summary is true.

**Why this priority**: a privacy promise is broken on every AI verb (T1).

**Independent Test**: run one AI verb through a stand-in provider on each route and search the captured outbound text for the title and
each track name.

**Acceptance Scenarios**:

1. **Given** Share title off and a song titled "Winter Letters" with tracks "Anna's bass" and "Lead", **When** the person runs an AI
   verb on the Claude API route, **Then** the outbound text holds `(title withheld)` and role names, and none of the three names.
2. **Given** the same song and settings, **When** the person runs the same verb on the Claude Code route, **Then** the same holds.
3. **Given** Share title on and Share track names on, **When** the person runs the verb, **Then** the title and the track names are
   sent (after redaction) and the summary says "Sent" for both.
4. **Given** the settings off, **When** the AI's reply changes the track named `bass 1`, **Then** the change lands on "Anna's bass" and
   the song keeps its own names.
5. **Given** Share title on and Share track names off (and, in a second row, the reverse), **When** the person runs the verb, **Then**
   only the shared one is sent (after redaction), the other is withheld as in scenario 1, and the summary says "Sent" for the shared one
   and "Not sent" for the other.

### User Story 2 - The summary says the whole song is sent (Priority: P1)

Before an AI verb the person reads the summary. Today it says a musical summary is sent. With this feature it says the song's notes
are sent.

**Independent Test**: open the privacy summary for each route and compare its "Sent" line with the outbound text of a verb.

**Acceptance Scenarios**:

1. **Given** Claude is chosen, **When** the person opens the privacy summary, **Then** a statement says AI verbs send every note of the
   song, and no statement says only a summary is sent for them.
2. **Given** a local server is chosen, **When** the person opens the summary, **Then** the `studio critique s5a` plan is named, as on the
   privacy page.

### Edge Cases

- A song with no title: nothing to withhold; the request holds no title line.
- Two tracks with the same role: numbered in track order (`bass 1`, `bass 2`).
- A track name that equals a role name (any case, for example "Bass"): left as it is, as in MG-611; a role name is not private
  (Clarifications). Its number still counts, so the next bass track is `bass 2`.
- The MGL cannot express the song and the plain event lines are sent instead: the same renaming applies.
- The reply uses a person's real track name instead of the role name: it is mapped to that track as today (the name came from the
  person, not from the request), and no name is added to a later request.
- A listed secret or personal term that is also a track name: track names are replaced first, then the redaction runs (the order of
  MG-611, src/ai/consent/privacy.cpp:386), so the placeholder is never renamed.
- A song with a private part: refused as a whole as today (MG-4342); nothing changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With Share title off, the outbound text of every AI verb on both routes (Claude API and Claude Code) MUST hold
  `(title withheld)` in place of the title in the MGL song text and in a chart text's title line, and the title MUST NOT appear anywhere
  else in it (plain event lines, scope, locks, maps, critique), outside comments in a chart text.
- **FR-002**: With Share track names off, the outbound text of every AI verb on both routes (Claude API and Claude Code) MUST name each
  track by its role name in the song text (MGL, plain event lines, a chart text's lane `name=` values), the scope, the locks text, the
  maps and the critique, and no track name other than a role name MUST appear in it, outside comments in a chart text.
- **FR-003** (text sent to an AI; WAITING FOR OWNER): FR-001 and FR-002 change the text sent to an AI. Implement only after the owner's
  yes, recorded in an "Owner decisions" section at the end of this spec.md (date, time in EST, the owner's words verbatim and the
  session that relayed them) and named in the ledger notes. Until the yes, nothing of FR-001/FR-002 is implemented and the request
  stays as today. If the owner declines, FR-001/FR-002 are dropped and FR-005's fallback sentence (which also waits for the owner)
  says that the title and track names are sent.
- **FR-004**: The whole song stays in the request (owner rule: the AI must see the notes).
- **FR-005** (shown text; WAITING FOR OWNER): The privacy summary MUST say what an AI verb sends. Proposed sentence for the
  `score_context` statement: "Sent: the song's notes (every track and section, as MGL or chart text, with any comments written in the
  chart text), its locks and the task's instructions. AI verbs need the notes to change them." (Reader T1R, 2026-12-24: the comments
  clause is added so that the summary covers the Clarification on chart comments; the whole sentence still waits for the owner.) The title and track name statements keep their text and become true by
  FR-001 and FR-002. If the owner declines FR-003, proposed instead: "Sent: the song title and track names, which AI verbs need to
  edit the song."
- **FR-006**: A reply that refers to a role name MUST be applied to the track it stands for; the song keeps its own names.
- **FR-007**: The pages (ai-composer.md around :1195-1197 and :1438-1443, privacy-security.md around :842) MUST say the same as the
  summary, in the same commit.
- **FR-009**: The name map MUST stay on this computer for the time of one request and MUST NOT be stored or sent; the request record and
  an opted-in transcript keep the outbound text as sent (with `(title withheld)` and role names). The AI's raw reply text is stored only
  when the person has turned transcripts on, as today; mapping role names back (FR-006) stores nothing new.
- **FR-010**: This feature changes no send rule: a verb is sent once, on the route the person chose, after the preview and consent of
  today; it is never resent by itself and never switched to another route or provider, and the offline path is unchanged.
- **FR-008**: A test MUST compare, for each route, the captured outbound text with the summary shown before the send, and fail when the
  summary says "Not sent" for the title or a track name that the text holds. This test is tasks.md T008 in
  tests/unit/test_privacy.cpp: it builds the verb request text (which both routes send byte for byte, plan) for the song in its MGL form
  (no chart: the decompiler path, src/mgl/decompiler.cpp:101) and in its chart form, and compares it with the summary for each route's
  provider. It also fails when the summary's "Not sent" metadata statement or the `score_context` statement contradicts a comment written
  in the chart text being sent. The route tests T003 (tests/gui/test_api_verb_route.cpp) and T004 (tests/gui/test_ai_verbs_gui.cpp)
  measure SC-001 on the captured outbound text of each route, in both song forms. (Reader T1R, 2026-12-24, after research R171/R172:
  the earlier wording named the two route files as the FR-008 test, which disagreed with T008.)

### Key Entities

- **Outbound text**: what one request sends; captured by the stand-in provider in tests.
- **Privacy summary statement**: id, text, sent flag (title, track_names, score_context, local_critic).
- **Name map**: role name to track, held only on this computer for the time of one request.

## Success Criteria *(mandatory)*

- **SC-001**: In 100% of AI verb runs with both settings off (each verb, both routes), the title and every track name are absent from the
  outbound text.
- **SC-002**: For each route, every "Not sent" statement of the summary is true of the captured outbound text.
- **SC-003**: Each planted fault turns red exactly the tests named for it and no other test; each run's CTest log is kept as the
  evidence, outside the repository (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4596-<plant>.log):
  - title left in the MGL song text (decompiler path) while the summary says withheld: T003, T004 and T008;
  - title or a lane `name=` left in the chart text: T003, T004 and T008;
  - a track name left in the locks text: T003, T004 and T008;
  - a reply's role name not mapped back to its track: T005;
  - the name map written into the call record: T005;
  - the comments clause dropped from the `score_context` sentence while a chart comment is sent: T008.
- **SC-004**: Replies that use role names are applied to the right tracks in 100% of the test cases.

## Assumptions

- The stand-in provider of the test suite captures the outbound text of both routes without any network or `claude` call.
- `(title withheld)` and role names are the forms the summary already promises.
- The library's short musical summary (ai-composer.md:1197) is not changed by this feature.
- Owner texts waiting: FR-003 and FR-005 (listed in the report to the lead).
- Dependencies: the privacy summary of MG-2356 (MG-179), whose statements this feature makes true, and the role names of MG-611
  (`songTrackAliases`, `effectiveTrackAliases`), which this feature reuses unchanged. Both are on main at the copy's commit.
