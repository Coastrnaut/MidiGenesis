# MG-569 Owner walkthrough checklist (personal audition and usability)

## Status

Prepared, not performed: every item below is `pending` until the owner fills a record. This is one person (the project
owner) using the studio on their own machine; it is not a participant study, and none is required (owner decision
OD-E1 in [protocol.md](protocol.md#owner-decisions)). An owner record shows what the owner did and thought on one
build; it does not show what other musicians would find. This page is the entry point; the detailed steps stay in the
documents it links. Validate with `mg_repo_check owner-walkthrough` (CTest `governance.owner_walkthrough`,
negative self-test `governance.owner_walkthrough_negative`).

## Before you start

1. Build Release (`cmake --preset windows-msvc`, then `cmake --build --preset windows-msvc-release -j 16`) and note the
   revision (`git rev-parse --short HEAD`).
2. Start `build\windows-msvc\Release\MidiGenesis.exe` (Studio 2.0 shell; add `--shell=classic` for the classic window).
3. Keep provider access off for everything except US6.
4. For each item you do, copy the record form below into `records/<ID>-<YYYY-MM-DD>.md`, fill it in your own words,
   then change the item's status to `performed (see records/<file>)`. Skip anything freely: a skipped item stays
   `pending`; an item you cannot do (no device, no tool) becomes `not performed (reason)`.

## Part A - Personal audition

**Time (estimate):** about 20 minutes, plus optional AU4 and AU5. Your own listening and judgement only.

| ID | Do | Write down | Reference | Status |
|---|---|---|---|---|
| AU1 | Create a first song offline from a two-sentence brief and play it once from start to end without editing. | Length, tracks you hear, first impression in a sentence. | [protocol.md W1 and W8](protocol.md#w8---personal-audition-checklist) | pending |
| AU2 | Listen again and mark the weakest places. | Sections that feel unfinished, transitions that jar, tracks that clash (bar numbers if you can). | [protocol.md W8](protocol.md#w8---personal-audition-checklist) | pending |
| AU3 | Load a plan in the composer workbench (View > Composer workbench), generate proposals, compare one with the song and listen to both with Audition candidate and Audition current. | Which version you prefer for that passage and why; whether you approved or left it. | [keyboard-journey.md KJ-12..KJ-17](keyboard-journey.md#step-catalogue) | pending |
| AU4 | Optional: export MIDI (File > Guided export...) and open it in your own DAW. | Which DAW and version; whether tracks, tempo and instruments arrived as expected. | [daw-compatibility.md](../../../../../guides/professional.md#reference-daw-compatibility-mg-104) | pending |
| AU5 | Optional: play the song on your MIDI device. | Device name; what you heard; anything stuck or missing. | `cmake/owner/midi_device_check.cmake` | pending |

## Part B - Usability walkthrough

**Time (estimate):** about 40 minutes for US1..US5; US6 only if you use a provider. Follow each W script as written.

| ID | Do | Write down | Reference | Status |
|---|---|---|---|---|
| US1 | First song from a brief. | Number of primary actions after setup; anything you had to search for. | [protocol.md W1](protocol.md#w1---first-song-from-a-brief) | pending |
| US2 | Edit the active track among layered tracks. | Whether only the active track changed; whether ghost tracks were clear without colour. | [protocol.md W2](protocol.md#w2---edit-the-active-track-among-layered-tracks) | pending |
| US3 | Review, audition and reject a proposal. | Where you looked for Reject (the approval inbox is not in the window yet: keyboard-journey.md KJ-F3). | [protocol.md W3](protocol.md#w3---review-audition-and-reject-a-proposal) | pending |
| US4 | Close and resume days later. | What you saw on reopening; whether anything was sent before you pressed Resume. | [protocol.md W4](protocol.md#w4---close-and-resume-days-later) | pending |
| US5 | Branch, compare and restore. | Whether both versions stayed; whether the diff named the changed notes. | [protocol.md W5](protocol.md#w5---branch-compare-and-restore) | pending |
| US6 | Provider consent and payload check, with your own key or local server; the existing consent, budget and privacy rules apply unchanged. | What the preview showed before sending; budget shown or labelled unknown. | [protocol.md W6](protocol.md#w6---provider-consent-and-payload-check) | pending |

## Part C - Accessibility

**Time (estimate):** about 30 minutes without Narrator, about 60 minutes with Narrator and contrast themes.

| ID | Do | Write down | Reference | Status |
|---|---|---|---|---|
| AC1 | Keyboard-only pass of the 21 journey steps with the mouse unused (KB1). | Every step you could not do, with its KJ step ID. | [keyboard-journey.md KB1](keyboard-journey.md#owner-checks) | pending |
| AC2 | Narrator scripts NR1..NR5. | What Narrator said at each step, in your words. | [accessibility-review.md](accessibility-review.md#narrator-scripts) | pending |
| AC3 | High-contrast scripts HC1..HC3. | Anything unreadable or told apart by colour only. | [accessibility-review.md](accessibility-review.md#high-contrast-scripts) | pending |
| AC4 | Optional: Accessibility Insights FastPass with the tab-stops step (FP1). | Missing or out-of-order tab stops. | [keyboard-journey.md FP1](keyboard-journey.md#owner-checks) | pending |

## Part D - Hardware and installation

**Time (estimate):** depends on hardware; each script prints its own plan with `-DryRun` first.

| ID | Do | Write down | Reference | Status |
|---|---|---|---|---|
| HW1 | GPU console check at the machine's own screen (not over Remote Desktop). | GPU, driver and the summary line. | `cmake/owner/gpu_console_check.cmake`, [owner-validation.md](../../../../owner/owner-validation.md#cmakeownergpu_console_checkcmake-mg-429-mg-544) | pending |
| HW2 | Clean Windows VM install check (administrator, Hyper-V). | Result lines and anything you did by hand with `-KeepVm`. | `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1`, [owner-validation.md](../../../../owner/owner-validation.md#hyperv-clean-vmps1-mg-123-mg-299-mg-351) | pending |
| HW3 | MIDI device check (output phrase, input keys, optional round trip). | Device, what it did, round-trip result. | `cmake/owner/midi_device_check.cmake`, [owner-validation.md](../../../../owner/owner-validation.md#cmakeownermidi_device_checkcmake-mg-521-mg-523) | pending |

The hardware scripts write their own evidence folders (`.autonomy/evidence/<ID>/owner-<UTC>/`); a short record here
only needs to point to that folder.

## Record form

One file per item and run in [records/](records/README.md), named `<ID>-<YYYY-MM-DD>.md` (for Part B and C items the
existing `W<n>-`, `NR<n>-`, `HC<n>-` and `KB1-` record names may be used instead). Leave fields empty rather than
guessing. A `performed` record needs Performer role `owner`, the date and the source revision. No names, e-mail
addresses or user-profile paths.

```text
- Walkthrough: AU1
- Status: pending
- Performer role:
- Date:
- Source revision:
- Build:
- Evidence class: owner-walkthrough
- Consent record:
- Observations:
- Issues:
- Owner decisions:
```

## Owner feedback

Your own judgement, in your words, with the date and where it came from: a record file (`records/<file>`) or a dated
message (`owner message YYYY-MM-DD`). An agent copies it here unchanged and never turns it into a general claim.

No owner feedback has been given for Round 3 yet.

Format for entries (replace the sentence above with the table when the first entry arrives):
`| Date | Source | Owner's words | Decision |`

## Forbidden claims

The checker rejects, outside this section, participant-study and human-result wording from the MG-315 protocol
("users found", "participants preferred", "usability confirmed", "proven usable", "statistically significant" and the
rest of its list), claims that the owner confirmed or approved something without a record, quality verdicts such as
"sounds great", and Narrator verification claims, unless the sentence negates them.

## Evidence status

No owner walkthrough, audition or feedback result is reported in this document. Every item is pending until a record
file with performer role, date and source revision exists, and the owner feedback section is empty until the owner
gives feedback.
