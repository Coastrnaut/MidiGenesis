# Feature Specification: The approval of a batch names what a restart costs (MG-4397)

**Feature Branch**: `feat/mg-4374-consent-texts`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "A person approves a batch once. Starting it again costs again, and the approval text doesn't say so. The text says it plainly in the
window, on the command line, in help and guide. Plans and prompts stay byte for byte, and approved plans stay valid." Ledger row MG-4397.

**What really happens** (read in the code, research.md section 1; the tests of user story 2 show it). "Starting it again" means three different things:

| The person | Sent again | Costs again |
|---|---|---|
| starts the same batch again | only songs that were not tried yet; no finished, held, refused, failed or uncertain song | nothing for songs already tried |
| reruns one song | this song | yes |
| makes the batch again as a new plan | every song | yes; the new plan needs its own approval |

The lead ruled on 2026-12-23: word it per case, and say in the approval that a rerun and a new batch cost again. The text is therefore:

> If you start this batch again, only songs that were not tried yet are sent; a finished, held, refused, failed or uncertain song is not sent again
> by itself. If you rerun a song, or make the batch again as a new plan, songs are sent again and cost again; an uncertain song may already have cost
> once. This approval covers reruns as long as it holds; a new plan needs its own.

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: "Not sent yet" or "not tried yet"? → A: Not tried. A song that was refused before it left the computer counts as tried and waits for a rerun
  (FR-005).
- Q: Is the state "held" named? → A: Yes. The song table of the window uses the word, so the text would otherwise leave out one state (FR-005).
- Q: Does the text name the hours that an approval holds? → A: No. They can be set (`--consent-max-age-hours`); the guide gives them (FR-009).
- Q: Does a changed text need a new approval? → A: No. The approval belongs to the plan's fingerprint; running batches must go on (FR-006).
- Q: Is the text kept in the approval file? → A: No, because the file has to keep every byte (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The approval says what comes later (Priority: P1)

A person who is about to approve a batch reads, beside the worst case, what starting again, rerunning and a new batch would send and cost.

**Why this priority**: the approval is given once and covers reruns; a person must know that before the yes. Today the window and the command say
"nothing is resent", which is true only while nobody asks for a rerun.

**Independent Test**: plan a batch in each window and with each command, and read the text before the approval.

**Acceptance Scenarios**:

1. **Given** the window **Make a batch of songs**, **When** the plan is shown, **Then** the text stands above **Approve** and the words "nothing is
   resent" are gone.
2. **Given** the tab **Song factory**, page Run, **When** the plan is made, **Then** the text stands with the plan's fingerprint before the approval.
3. **Given** the command line, **When** a batch is asked for, planned, shown with `--dry-run`, or an interleave is shown with `--dry-run`, **Then**
   the text is printed before the approval command can be typed; and it is printed again when the approval is recorded.
4. **Given** the help of `factory`, **When** the person reads it, **Then** it holds the text.

---

### User Story 2 - The text is true (Priority: P1)

Each half of the text matches what the program does.

**Why this priority**: an approval text that promises something else misleads about money.

**Independent Test**: a batch with a stand-in that leaves one song finished, one held, one refused, one failed, one uncertain and one not tried; then start
again, rerun, and plan again.

**Acceptance Scenarios**:

1. **Given** such a batch, **When** it is started again, **Then** exactly the song that was not tried yet is sent.
2. **Given** the same, **When** one song is rerun, **Then** exactly this song is sent again, with the same text, under the same approval.
3. **Given** the same songs planned in a new folder, **When** it is started without a new approval, **Then** it is refused where an approval is
   needed; with one, every song is sent.

---

### User Story 3 - Nothing that was approved changes (Priority: P1)

This text never costs a person who approved a plan a new approval.

**Why this priority**: batches are running; a changed plan or request would stop them.

**Independent Test**: a plan and approval written before the change, and the same after it.

**Acceptance Scenarios**:

1. **Given** the same songs and settings, **When** they are planned before and after the change, **Then** the plan, its fingerprint and every request
   are equal byte for byte.
2. **Given** an approval recorded before the change, **When** the batch is started after it, **Then** the rules that decide whether it counts are the
   same as before: the plan's fingerprint, Claude Code's version, the approval's age, the program that recorded it and
   the login's folder (`CLAUDE_CONFIG_DIR`, MG-3911).

### Edge Cases

- A song that Claude Code cut off and the program continues in further requests: this is a setting of the plan with its own warning beside this
  text (MG-3912). It isn't a restart.
- A batch that waits for a new usage period (`--wait-for-reset`) sends only songs that it has not sent; the help says so already.
- The approval has expired: a start and a rerun are refused until the plan is approved again.
- The program itself was replaced by a newer one: Claude Code sends of that run are refused with `consent.stale` until the same plan is approved
  again. This rule is older (MG-3675), holds for every new program and is not changed here; "as long as it holds" in the text covers it.
- A finished song can be rerun on the command line; the window offers a rerun only for held, failed, refused and uncertain songs.
- A song that Claude's safety check stopped is not rerun with the same text; the program refuses. The text says "if you rerun"; the refusal costs nothing.
- A test route or a model on this computer costs no money; the text says "cost again", which is then again nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The text above MUST be the same, word for word, in both windows, in the output of the commands and in the help. It stands in one place.
- **FR-002**: Both windows MUST show it before the approval can be given.
- **FR-003**: `factory ask`, `factory plan`, `factory run --dry-run` and `factory interleave --dry-run` MUST print it, and `factory consent` MUST
  print it when the approval is recorded.
- **FR-004**: The words "nothing is resent" MUST be gone from the two texts that show the worst case of a batch before the approval.
- **FR-005**: Every statement of the text MUST match what the program does for finished, held, refused, failed, uncertain and not yet tried songs.
- **FR-006**: Plans, prompts, requests, the plan's fingerprint and the approval file MUST keep every byte, and the rules
  that decide whether an approval counts MUST stay as they are. The text MUST NOT be one of them.
- **FR-007**: What is sent, when, and what a rerun does MUST NOT change.
- **FR-008**: The lines that other programs read (`plan sha256 ...`, the approval command, "nothing was sent", the cell lines, the text between the
  lines of dashes) MUST stay as they are.
- **FR-009**: The guides MUST say the same: the command line guide, the guide to the AI composer and the privacy guide.
- **FR-010**: The tests MUST use the test route or a stand-in for Claude Code; no real program and no provider.

### Key Entities

- **Approval**: the person's yes to one exact plan. It names the plan's fingerprint, not the text of the window.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 places (2 windows, 5 outputs, the help) hold the text once.
- **SC-002**: Of 6 songs (finished, held, refused, failed, uncertain, not tried), a second start sends exactly 1; a rerun sends exactly 1; a new
  plan sends all 6.
- **SC-003**: 0 changed bytes in the plan, the requests and the fingerprint for the same input; 0 changed rules for when an
  approval counts.

## Assumptions

- The ledger row says "starting it again costs again". This is true for a rerun and for a new plan, not for the same batch, so the text names each
  case. The lead confirmed this.
- The text stands for every route, so that a person learns it once.
- The question before a rerun of an uncertain song (MG-3914) stays as it is.
- Which public page names this behaviour: `docs/cli/README.md` (section "Song factory"), `docs/guides/ai-composer.md` (batches) and
  `docs/guides/privacy-security.md` ("Batches"). All three change.
