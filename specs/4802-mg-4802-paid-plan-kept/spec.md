# Feature Specification: A paid plan of Compose is kept before it is used

**Feature Branch**: `feat/mg-4802-paid-answers-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4802 (sweep L, finding 2, confirmed): "Generate > Compose stores the paid plan before it is checked or used: a crash, a late Cancel or a failed compose never loses it. MG-4441 covers closing the window only."

## Words

- **Plan answer**: the text that the AI sends back when Generate > Compose asks it for a song plan. One Compose can bring two: the first one, and a second one when the first could not be used.
- **Kept plan**: a plan answer that is stored on this computer, in the studio's own data folder.
- **Used plan**: a kept plan whose song was put in place, or an earlier answer of the same Compose.
- **Denied answer**: an answer that the safety checks refuse as untrusted (MG-489). By MG-4612 it is never written to disk.

## Today

The plan answer exists only inside the running job. It is gone when the studio is killed before the song is in place, when Cancel is pressed after the answer arrived, when the song cannot be composed from it, and when a check refuses it. The request was paid each time.

## Clarifications

### Session 2026-12-25

Lead-side defaults, reversible.

- Q: Where is a plan answer kept, given that Compose makes a new song and there may be no song folder? → A: In the studio's own data folder, with the storage step that already keeps the replies of Claude Code; no new kind of store.
- Q: Does a refused request to store stop the money? → A: Yes. A folder that cannot be written stops the first request; a failed store stops the second one.
- Q: What happens in the classic window, which has no notice list, when a lock refuses the finished song? → A: The plan is kept and not used; the status line says so, and "Kept AI plans..." in the Generate menu opens the same window in both layouts.
- Q: When may a kept plan leave the disk? → A: Only when the person deletes it. Used plans stay readable in the window but are never announced.
- Q: Are denied answers stored? → A: No (MG-4612). They are held in the window until the studio closes, and closing asks first.
- Q: Who asks at closing about an answer that is only in the window? → A: This item, in the words of the other AI windows (MG-4260). MG-4441 covers closing during a request and names this place in its list.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The paid plan survives (Priority: P1)

A person asks a paid AI for a plan with Generate > Compose. The answer arrives. Whatever happens next, the answer is on the computer.

**Why this priority**: a lost answer is lost money, and asking again costs again.

**Independent Test**: a stand-in AI answers; the studio is killed, cancelled, or the plan is refused; the text of the answer is found on the computer each time, after one send.

**Acceptance Scenarios**:

1. **Given** a stand-in that answers with a plan that a check refuses, **When** the second request reaches the stand-in, **Then** the first answer is already stored, byte for byte.
2. **Given** a stand-in whose first answer was stored, **When** the studio process dies during the second request, **Then** the next studio names the kept plan and sends nothing.
3. **Given** a request under way, **When** the person cancels the job and the answer still arrives, **Then** the song is not changed, the plan is kept and a notice says so.
4. **Given** the data folder cannot be written, **When** the person starts Compose with the AI, **Then** nothing is sent and the status line says why.

---

### User Story 2 - The person gets at the plan without paying again (Priority: P1)

After a stop or a failure the person opens the kept plan from the notice, reads it, and makes the song from it. No AI is asked.

**Why this priority**: a stored text that nobody can find is as good as lost.

**Independent Test**: with one kept plan, press "Show the plan" in the notice, then "Make the song"; the song is in the window and the stand-in counted no further request.

**Acceptance Scenarios**:

1. **Given** a kept plan that is valid, **When** the person presses "Make the song", **Then** the song is composed on this computer, put in place under the usual lock and unsaved-song rules, and labelled as made from an AI plan; 0 requests are sent.
2. **Given** a kept answer that is no valid plan, **When** the person opens it, **Then** the text can be read, copied, saved elsewhere and deleted, and the button that makes the song is off with the reason beside it.
3. **Given** a kept plan, **When** the person deletes it and confirms, **Then** its file is gone and it is not offered again.
4. **Given** a kept plan that was not used, **When** the studio starts again, **Then** the notice is shown again until the plan is used or deleted.

---

### User Story 3 - A Compose that works stays quiet (Priority: P2)

When the song is made and put in place there is nothing to rescue, so nothing extra is shown.

**Why this priority**: a notice after each success would be ignored when it matters.

**Independent Test**: a normal Compose with the stand-in: no kept-plan notice now or at the next start.

**Acceptance Scenarios**:

1. **Given** a valid plan answer, **When** the song is put in place, **Then** no kept-plan notice is shown, now or at the next start.
2. **Given** a song that was composed but refused by a lock, in either layout, **When** it is not in place, **Then** the plan still counts as not used and can be opened.

### Edge Cases

- The answer cannot be written although the folder was ready before: the text stays in the window until the studio closes, the notice (in the classic window the status line) says that it is only there, and no second request is sent for this Compose.
- The studio is killed while an answer is only in the window: that text is lost. This is the one exception; the notice says that it isn't stored.
- A later answer is on disk while an earlier one is only in the window: the notice names both.
- A kept file cannot be read: it is listed with its name and the reason.
- A second studio starts while a Compose runs in the first one: it can name that Compose's stored plan, so the notice at the start says only that no song was made from it yet.
- A denied answer or the cut-off part of one: it is held in the window only, never on disk (MG-4612), and shown as plain text.
- An answer without any text: there is nothing to keep, and no notice.
- Two Compose jobs at the same time: each keeps its own answers; a file is never replaced.
- A kept file that was removed or changed by another program: a removed one is not listed; a changed one is checked again like any other text before a song is made from it.
- The classic window has no notice list: its status line says that the plan is kept and where to open it.
- A lock or an unsaved edit refuses the finished song in the classic window: the plan is kept. The finished song is kept too, by MG-4843.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST store the full text of each plan answer of Generate > Compose with a paid AI on this computer before it checks the text, sends another request or composes. The only exceptions are a denied answer (FR-010) and an answer whose file cannot be written (FR-003).
- **FR-002**: Before the first request the studio MUST make sure that an answer can be stored. If not, nothing is sent and the status line gives the reason.
- **FR-003**: If storing an answer fails, the studio MUST NOT send another request for this Compose and MUST hold the text in the window until the studio closes and say that it is only there and why, in both layouts.
- **FR-004**: When a Compose ends without its AI plan in place (cancelled, failed, made offline, or the song not put in place), the studio MUST show one notice that a plan is kept, with a button that opens it. When no song can be made from the answer, the notice MUST say so. While the composed song itself is still offered ("Use the composed song"), that offer stands alone.
- **FR-012**: The Generate menu MUST offer "Kept AI plans..." in both layouts; without a kept plan the window says that there is none.
- **FR-005**: At its start the studio MUST show that notice when a kept plan that can still make a song was not used. It MUST NOT send anything.
- **FR-006**: The person MUST be able to read, copy, save elsewhere and delete a kept answer.
- **FR-007**: The person MUST be able to make the song from a kept valid plan without any request. The text goes through the same plan checks as a new answer.
- **FR-008**: A kept plan MUST count as used only when its song was put in place. A used plan is not offered again.
- **FR-009**: What is sent to the AI MUST stay byte for byte as it was.
- **FR-010**: A denied answer MUST NOT be written to disk.
- **FR-013**: Before the studio closes, it MUST ask about each answer that is only in the window: save it as a file, discard it, or go back. Going back keeps the window open with the answer in view. An answer that the person saved is not asked about.
- **FR-011**: A kept plan MUST stay outside the song and its portable archive.

### Key Entities

- **Kept plan**: the answer's text, when it arrived, whether it was used.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each of the four cases (killed, cancelled late, compose failed, plan refused) 100% of the text of the stored plan answers is readable afterwards; an answer that is only in the window (FR-003, FR-010) is readable until the person closes the studio and chooses to discard it.
- **SC-002**: Making the song from a kept plan sends 0 requests.
- **SC-003**: A successful Compose shows 0 kept-plan notices.
- **SC-004**: With today's behaviour planted back, the tests of SC-001 fail.

## Assumptions

- Only the paid way (Claude) is in scope. Compose with a compatible model accepts only an address on this computer: any other address is refused before the consent question, with every network mode, so no paid answer can come that way. A test holds this; a change that lets such an address through must also store its answers.
- Closing the window during a request belongs to MG-4441; the repair request after a Cancel belongs to MG-4441 too.
- The song made from a kept plan takes its title from the plan. The seed of the lost job, a title typed for it and its choice "Drums follow the other parts" are not stored, so the song may differ from the one that would have been made.
- The same storage step as for the replies of Claude Code (MG-4373) is used; it protects against a stopped program, not against a sudden power cut.
- The wording of the notice and the window is a default that the owner may change.
- MG-4835 (Generate > Compose and the locks) has no spec of its own (lead, 2026-12-25). This item covers its lost plan: when a lock refuses the song, the paid plan stays on disk, in the classic window too. MG-4883 checks the locks before the request.
