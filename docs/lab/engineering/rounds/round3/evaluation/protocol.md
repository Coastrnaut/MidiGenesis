# MG-315 Evaluation protocol (Round 3 Studio 2.0)

Status: protocol only. Every walkthrough, accessibility check and optional session below is `pending`. Validate with
`mg_repo_check evaluation-protocol` (CTest `governance.evaluation_protocol`; negative self-test
`governance.evaluation_protocol_negative`). Sources: S410..S413 in [the source register](../../../../../../tools/repo_check/data/research/source-register.md);
research note: [evaluation-protocol.md](../../../research/studio-research-notes.md#mg-315-evaluation-protocol-research-note).

## Purpose and owner decision

This protocol says how Round 3 features are evaluated by people, and how that evidence is kept apart from
automation. The owner has decided that no human-participant study is required (owner decision OD-E1 below; Round 2
human gates MG-070..MG-075 and MG-119 were recorded as not applicable for the same reason). Therefore:

- The only planned human evaluator is the project owner. An owner walkthrough is one person (n = 1, the project
  owner) using the native application on their own machine. It can show that a journey is possible, find defects
  and record the owner's own judgement. It cannot show that other musicians find the studio usable, and it is never
  participant research.
- A session with another person is optional, needs a consent record first, and no feature gate depends on it.
- Automated tests and scripted journeys (for example MG-314 usability baseline, MG-552 task success harness) are
  automation. They measure the software, not people.
- Unperformed work stays `pending`. Nothing in this repository may report a human result that was not observed and
  recorded with the record form below.

## Evidence classes

| Class | Produced by | Can support | Cannot support |
|---|---|---|---|
| automated | CTest, Qt Test, Python checkers, optional owner-run tools such as Accessibility Insights FastPass (S412) | "the software behaves as specified in this test", computed thresholds such as contrast ratios (S410) | anything about how people experience the studio |
| scripted-measurement | scripted journeys counting actions, time and errors on the software (MG-314, MG-552) | measured step counts and timings of the scripted path on a stated host | discoverability or preference for people, or any claim beyond the scripted path |
| owner-walkthrough | the project owner following a W script below and filling a record | "the owner completed or could not complete this journey on build X", defects, owner decisions | general usability, other users' preferences, statistics |
| participant-session | optional consenting session with another person (pseudonym P<n>, consent C<n>) | qualitative observations from that session, stated with its n | statistics, generalisation, anything without a consent record |

Reports quote the class next to every result. Mixing classes in one sentence without naming each is not allowed.

## Owner walkthrough scripts

Each script is performed on a Release build of a committed revision. Use a fresh copy of the project folder named
in the preconditions, keep provider access off unless the script says otherwise, and fill one record per run.

### W1 - First song from a brief

**Journey:** describe a short song in plain language and get a playable multi-track draft offline.
**Preconditions:** fresh start of the application, offline (no provider configured), empty project.
**Steps:**
1. Start the application and choose the simple (AI-first) workspace.
2. Type a two-sentence brief (genre-neutral, no artist names) and start composition with native algorithms.
3. Wait for the draft; open the arrangement and the piano roll.
4. Play the draft from the start with the transport.
5. Save the project.
**Success criteria:** draft with at least two tracks appears; playback starts; save completes and is reported; the
number of primary actions after setup is recorded (design target <= 3, autocreator section 5; target, not observed).
**Features:** MG-447, MG-448, MG-375, MG-394
**Evidence class:** owner-walkthrough
**Status:** pending

### W2 - Edit the active track among layered tracks

**Journey:** change notes on one track while other tracks stay visible and protected.
**Preconditions:** project from W1 (or any project with three or more tracks).
**Steps:**
1. Open the piano roll and select a track as active.
2. Confirm the other tracks are shown as ghost layers with a non-colour cue.
3. Add, move and resize one note on the active track.
4. Try to click a ghost-layer note and observe that it is not edited.
5. Undo and redo the change.
**Success criteria:** only the active track changes; ghost notes are distinguishable without colour; undo/redo
restores each state; active-track switch takes one action (design target).
**Features:** MG-409, MG-411, MG-412, MG-413, MG-420, MG-421, MG-532
**Evidence class:** owner-walkthrough
**Status:** pending

### W3 - Review, audition and reject a proposal

**Journey:** inspect an AI or algorithm proposal, compare it and reject it without losing it.
**Preconditions:** a project with at least one pending proposal (native strategy is sufficient).
**Steps:**
1. Open the approval inbox and select the proposal.
2. Open the before/after view and audition both versions.
3. Reject the proposal.
4. Find the rejected candidate again in history.
**Success criteria:** the score is unchanged after rejection; the rejected candidate is retained and findable;
audition and reject each take one action (design target).
**Features:** MG-454, MG-455, MG-498, MG-500, MG-509
**Evidence class:** owner-walkthrough
**Status:** pending

### W4 - Close and resume days later

**Journey:** close mid-session and continue later without reconstructing the AI conversation.
**Preconditions:** project with a running or paused session and at least one pending task.
**Steps:**
1. Pause the session and close the application normally.
2. Reopen the application and the project.
3. Read the pending-task summary; confirm no request was sent automatically.
4. Press Resume.
**Success criteria:** musical state, tasks and decisions are present; no provider contact before Resume; restore takes
at most three actions and resume at most two (design targets).
**Features:** MG-345, MG-346, MG-359, MG-370, MG-404
**Evidence class:** owner-walkthrough
**Status:** pending

### W5 - Branch, compare and restore

**Journey:** try an alternative on a branch and go back to the original.
**Preconditions:** project with at least three revisions.
**Steps:**
1. Create a named branch from the current revision.
2. Make one edit on the branch.
3. Open the version diff between branch and main.
4. Restore the original revision as a new revision.
**Success criteria:** both versions exist; the diff names the changed notes; restore does not rewrite history.
**Features:** MG-380, MG-381, MG-383, MG-386
**Evidence class:** owner-walkthrough
**Status:** pending

### W6 - Provider consent and payload check

**Journey:** use Claude or local Qwen for one role with explicit consent and see what leaves the machine.
**Preconditions:** owner-configured provider profile (owner's own key or local LM Studio server); budget set.
**Steps:**
1. Assign a provider to one role.
2. Start a task for that role and open the payload preview before sending.
3. Read the destination, the data-recipient notice and the retention notice.
4. Approve once, then cancel a second request before it is sent.
**Success criteria:** nothing is sent before approval; the preview names the destination and the provider notice
(docs/lab/reference/guides/provider-privacy-notice.md); the cancelled request is not sent; budget use is shown or labelled unknown.
**Features:** MG-484, MG-486, MG-487, MG-495
**Evidence class:** owner-walkthrough
**Status:** pending

### W7 - Keyboard-only and Narrator pass

**Journey:** complete W1 steps 1-4 and W3 steps 1-3 without a mouse, then with Narrator running.
**Preconditions:** Windows Narrator available; mouse unplugged or unused; record the Windows build.
**Steps:**
1. Without Narrator, perform the journey with the keyboard only; note every control that cannot be reached.
2. Start Narrator (Ctrl + Windows logo key + Enter, S411).
3. Repeat the journey and note what Narrator announces for the prompt, the track list, the piano roll note list,
   the proposal and the approve/reject controls.
4. Turn on scan mode (Narrator key + Spacebar, S411) in the approval inbox and read the proposal summary.
**Success criteria:** every step is reachable by keyboard with visible focus; each control announces a name and an
actionable state; no decision depends on colour alone.
**Features:** MG-527, MG-528, MG-529, MG-530, MG-537, MG-540, MG-568
**Evidence class:** owner-walkthrough
**Status:** pending

### W8 - Personal audition checklist

**Journey:** listen to a finished draft and record the owner's own musical judgement.
**Preconditions:** a full-song draft (W1 or an autonomous session promoted by the owner).
**Steps:**
1. Play the whole song once without editing.
2. Note sections that feel unfinished, transitions that jar and tracks that clash.
3. Request one revision for the weakest section and audition it against the original.
4. Accept or reject and note why.
**Success criteria:** the owner's notes are recorded as the owner's judgement only; the revision request and the
decision are stored in history.
**Features:** MG-374, MG-505, MG-569
**Evidence class:** owner-walkthrough
**Status:** pending

## Record form

Copy the block below into `docs/lab/engineering/rounds/round3/evaluation/records/W<n>-<YYYY-MM-DD>.md` (one file per run; see the
records [README](records/README.md)). Leave fields empty rather than guessing. Status is `pending`, `performed`, or
`not performed (reason)`. A `performed` record needs Date, Source revision (commit hash) and Performer role.
Performer role is `owner` or a pseudonym `P<n>`; never a name, e-mail address or user-profile path.

```text
- Walkthrough: W<n>
- Status: pending
- Performer role:
- Date:
- Source revision:
- Build:
- Evidence class:
- Consent record:
- Observations:
- Issues:
- Owner decisions:
```

Evidence class is one of `automated`, `scripted-measurement`, `owner-walkthrough`, `participant-session`. An
`owner-walkthrough` record has Performer role `owner`. A `P<n>` performer or a `participant-session` record needs
Consent record `C<n>`. Observations describe what happened, in the performer's words or the owner's notes; they are
not summarised into scores.

## Optional consenting human session

This section is optional. No Round 3 feature, gate or release depends on it, and its absence is never reported as a
failure. If the owner chooses to invite someone:

1. Before any observation, the owner and the person agree a consent record `C<n>` (kept locally by the owner, not in
   the repository) stating the purpose, what is noted, that no audio or video of the person is recorded unless they
   agree separately, that they may stop at any time without giving a reason, and that their notes are deleted on
   request.
2. The person is referred to only as `P<n>`. No names, contact details, ages or other personal data are written.
3. Method: thinking aloud (S413). The person performs one W script while saying what they think; the owner stays
   mostly silent and marks every place where a prompt or help may have influenced them.
4. Record with the record form, evidence class `participant-session`, Consent record `C<n>`.
5. Report only qualitative observations with the number of sessions stated. Thinking aloud with a few sessions does
   not support statistics or general claims about musicians (S413 limitations).
6. Withdrawal: on request, delete that person's record file in a scoped commit and note "withdrawn" in the owner
   decision log without details.

## Accessibility checks

Thresholds are WCAG 2.2 success criteria used as desktop design targets, not a conformance claim (S410). Results stay
`pending` here; the owning features record them.

| ID | Check | Threshold or command | Source | Evidence class | Owner feature | Result |
|---|---|---|---|---|---|---|
| A1 | Text contrast of theme tokens (light, dark, high contrast) | at least 4.5:1, large text 3:1 (SC 1.4.3), computed from token colours | S410 | automated | MG-533 | pending |
| A2 | Non-text contrast of track colours, note outlines, focus ring and state indicators against the roll background | at least 3:1 (SC 1.4.11), computed | S410 | automated | MG-533, MG-410 | pending |
| A3 | Colour is never the only cue for track identity, ghost layer, proposal or lock | non-colour cue present (SC 1.4.1) | S410 | owner-walkthrough | MG-532 | pending |
| A4 | Keyboard reachability and focus order for W1, W3 and the piano roll note list | all functions operable by keyboard (SC 2.1.1); focus visible and not hidden (SC 2.4.7, 2.4.11) | S410 | owner-walkthrough | MG-527, MG-528 | pending |
| A5 | Narrator names and states for prompt, tracks, notes, proposals, approve/reject | start Narrator with Ctrl + Windows logo key + Enter; each control announces name and state | S411 | owner-walkthrough | MG-529, MG-530, MG-540 | pending |
| A6 | Narrator scan mode reading of proposal summary and alerts | Narrator key + Spacebar, arrow keys | S411 | owner-walkthrough | MG-537, MG-568 | pending |
| A7 | Automated focus traversal and accessible-name tests in the native test suite | every interactive widget has a non-empty accessible name; tab order matches visual order | S410 | automated | MG-528, MG-529 | pending |
| A8 | Optional owner-run Accessibility Insights FastPass (owner installs the tool; nothing downloads automatically) | FastPass automated checks and tab-stops test | S412 | automated | MG-540 | pending |

An unavailable tool or screen reader gives `not performed (reason)`, never `pass`.

MG-540 prepares the owner's Narrator scripts (NR1..NR5) and high-contrast scripts (HC1..HC3) for W7, A3..A6 and A8 in
[accessibility-review.md](accessibility-review.md); the results above stay pending until a record exists.
MG-568 automates the W7 keyboard-only journey in both shells (automated evidence, failures tracked in a register) and
lists the owner checks with a KB1 record form in [keyboard-journey.md](keyboard-journey.md); W7 itself stays pending.
MG-569 gathers the owner's personal audition (W8 refined), W1..W6, the accessibility checks and the hardware scripts
into one checklist with an owner feedback section: [owner-walkthrough.md](owner-walkthrough.md).

## Local instrumentation

- Off by default and owner-started only. MidiGenesis has no telemetry and this protocol adds none.
- Allowed during a walkthrough: a manual stopwatch and action tally written into the record, or a local log file the
  owner creates and keeps next to the record in `docs/lab/engineering/rounds/round3/evaluation/records/` (or outside the repository).
- Any future in-app measurement (MG-314, MG-545) writes only to a local file the owner chooses, makes no network
  connection, contains no prompt text, credentials, names or user-profile paths, and can be deleted by deleting the
  file.
- Scripted timings are reported with the host description and variance, as scripted-measurement, never as owner or
  participant results.

## Owner decisions

| ID | Decision | Source and date | Effect |
|---|---|---|---|
| OD-E1 | No human-participant study is required. | Owner decision 2026-11-30 recorded in docs/lab/engineering/rounds/round2/owner-review.md (MG-286 row); restated in autocreator.md acceptance for MG-315 and MG-569 | Owner walkthroughs are the only planned human evaluation; no gate waits for participants. |
| OD-E2 | Optional sessions with other people are allowed only with a prior consent record and pseudonyms. | This protocol; default chosen autonomously 2026-11-30 (reversible, owner may change) | Participant data never enters the repository except pseudonymous records. |
| OD-E3 | The owner decides if and when to run each walkthrough; there is no deadline and no agent performs one on the owner's behalf. | This protocol; default chosen autonomously 2026-11-30 (reversible) | Records exist only for walkthroughs the owner actually ran; downstream gates cite them as pending otherwise. |

Further owner decisions made during walkthroughs are recorded in the record field "Owner decisions" and copied here
with their record file name.

## Forbidden wording

The checker rejects these outside this section, in the protocol and in every record: claims that "users
preferred", "participants preferred", "users loved", "users found", "participants found", "participants rated",
"users rated", "user testing showed", "user research shows", "user study showed", "validated with users",
"usability confirmed", "proven usable", "our participants", "our users", "users told us", "we interviewed",
"musicians told us", "statistically significant"; any sentence that calls an owner walkthrough, scripted journey or
automated check "participant research", "user research", a "user study" or a "usability study" without negating it;
and stated participant counts in this protocol.

## Limitations

- An owner walkthrough is a single expert-user observation by the person who commissioned the software; it is
  biased by familiarity and cannot stand in for other musicians.
- WCAG 2.2 thresholds target web content; meeting them in a desktop application is a design target only (S410).
- Narrator behaviour varies by Windows build (S411); one owner pass on one machine is one observation.
- Automated accessibility tools find only some problems (S412); passing them is not accessibility.
- The wording checker is a guard against inflated claims, not proof that a report is honest; the lead still reviews
  records against raw evidence.

## Evidence status

No participant study is required, and no human result in this protocol has been observed. Every walkthrough,
accessibility check and optional session above is pending until a record file with a performer role, date and
source revision exists.
