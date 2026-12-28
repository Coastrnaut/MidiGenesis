# Converge: how MG-5231 was joined with MG-5239 and MG-5268

**Written by**: the builder of the join, not an outside reader. Outside reading: closeout/converge-5231-g12.md at 8c51e49c1b, and a second one at 2da41ac15b; what changed after that (N1 and the next line of the table below) is still to be read.
**Joined**: ca51c63756 = MG-5231 at 215fd0d423 with MG-5239 and MG-5268 at a7cd5d1480 (which holds the gate-11 state 6ce317f03b).

## Place by place

| Place | From MG-5239 and MG-5268 | From MG-5231 | How it stands now |
|---|---|---|---|
| `src/ai/api_verb_route.cpp`, after the provider call | The booking counts the higher price when a dearer model answered, also without a usage (`worstCaseOfAnswer`). An answer without a model name keeps the whole reservation | The text is stored exactly as it came, then the `answer` line is written | Order: call, take the text, store it, `answer` line, work out the cost, book, closing line, return. Storing never changes a booking, and a booking never changes the text |
| `src/ai/api_verb_route.cpp`, the text of another model's answer | The answer is refused, and its words come back as refused text | Every text that came back is stored | It is stored as `refused`: shown once, never applied, booked at its own price |
| `src/ai/api_verb_route.cpp`, before the call | The reservation and its limits, unchanged | "Not writable = nothing sent" | The folder check stands before the cost limit lock and the reservation, so its refusal books nothing |
| `include/midigenesis/ai/api_verb_route.h` | No change in this file | New fields, readers and test seams | MG-5231's file |
| `src/gui/api_verb_transport.cpp`, `.h` | From gate 11 (MG-2576): a retired saved model is asked about first at every send and once more as the last step before the request leaves | The answer's file is handed to the panel | Both. The last question before a send is the joined one (retired model, song, locks) |
| `src/gui/ai_verb_panel.cpp`, `.h` | From gate 11 (MG-2576): the retired model's own words. A test-only switch of MG-4740 | An unused answer comes back; the used mark is set before applying | Both, in separate places |
| `src/gui/ai_answer_box.cpp` | From gate 11 (MG-5234): the suggested folder follows an own profile | The used mark, and the text for a failed write | Both, in separate places |
| `src/gui/mainwindow.cpp`, `.h` | From gate 11: own profile, the track in front, closing with an unsaved action answer | Unused answers are looked for at opening, and deleted with the song's AI exchanges | Both. The window and the route take the answers folder from the same function (`verbApiFolder`), also with an own profile |
| `tests/core/CMakeLists.txt` | `core.mg5268_other_model` | `core.mg5231_answer_stored_first` | Both tests are registered. This was the only conflict git named |
| `.specify/feature.json`, `.autonomy/ledger.json`, `docs/lab/engineering/backlog/plan.md` | The newer content | An older merge of main | The newer content; MG-5231 changes none of the three |

## Changed because of the join

- **New test for the join** (`otherModelsAnswerStoredCase` in `api_verb_route_check.cpp`): a dearer model's refused answer is in
  its file, byte for byte, while nothing is booked yet. Afterwards its own price is booked, with a usage and without one.
- **Older tests moved to the new contract**, because they still expected "only in this window" or no `answer` line:
  - `test_mg4048_verb_reply_refused`: a cut-off, refused or broken answer and another model's answer are in their file; no record holds their words.
  - `core.shared_log`: 50 requests of two programs give 50 open, 50 answer and 50 closing lines, and 50 stored answers.
  - `test_verb_reply_kept`: 11 functions, see the next section.
- **One fault found while reading, fixed** (FR-017, last part): when the song of an applied answer could not be stored after
  all, or a brief's song could not be applied any more, the answer kept its used mark and was not offered again. The mark is now
  taken back. Test: `markTakenBackWhenTheSongIsNotStored` in `test_api_verb_route`.

## Changed after the outside reading (closeout/converge-5231-g12.md)

| Finding | How it stands now | Test |
|---|---|---|
| F1: an answer to Ask, or one in which the AI declined, came back at every opening as "that you didn't use" | It is marked used as soon as it has been shown (ruling 487) | `askAndDeclinedAreUsedOnceShown` in `test_verb_reply_kept` |
| F2: an answer that was brought back can't be applied, but the words suggested it | The words say "You can show or copy it", and FR-006 says it too. Applying it is MG-5284 | `latePanelBringsItBack`, `cantTellNotMarked`, `refusedShownOnceThenSeen` |
| N1 (second reading): "Delete all records..." also deletes the stored answers, and its question didn't say so | The question says: "The stored answers of the Claude API for this song are deleted too, also those you didn't use." | `recordsWithoutTextAreToldAndDeleted` in `test_mg4207_session_record` |
| Second reading: an answer to Ask that came after Cancel was shown, but came back as "that you didn't use" | It is marked used as soon as it has been shown, like every answer to Ask | `askAfterCancelIsUsedOnceShown` in `test_verb_reply_kept` |
| F4: a whole answer after Cancel was stored as `cut_off` | It is stored as `whole` | Case (c) of `answer_stored_first` |
| F7: could a panel get another song's answer? | Yes, in one case: while the window **New song with AI** was open, its panel got the answer of the song that was opened beside it, and that song's own panel then didn't. An answer now goes only to a panel of its own song. A second stored song can't be opened in the same studio window at all (`doc.ws.attached`) | `secondSongInTheSameWindow` |
| "The newest is shown" was said even when no panel showed it | Said only when a panel shows it | `twoAnswersCounted` |

Not repaired here, for MG-5284: F3 (dropping an answer marks nothing), F5 (Linux and macOS: a file whose folder can't be flushed counts
as not saved) and F6 (a second panel built later can show an answer that the first panel received in this session).

### What each moved function of `test_verb_reply_kept` proves now, for the Claude API

| Function | What it proves now |
|---|---|
| `refusedReply` | After a refused check, a failed keep or a refused Apply, the reply is in its own file and in no other, byte for byte; the status and the answer area name that file; closing asks nothing |
| `failedCallWithText` | The part that came before a failure is in its file, and the status names it |
| `unreadableReply` | A reply that can't be read is in its file and in no other, and the status names it |
| `privatePartsAreNamed` (was `privatePartsAreOnlyInTheWindow`) | A reply with an e-mail address is stored as it came, in that one file only. The window still names the kind of personal data, before the person's own file is written |
| `unsavedReplyIsAskedAboutBeforeTheNextSend` | When the write fails after the reply came, no file holds it, the new sentence says so, and the next send asks first |
| `savedReplyAsksNothing` | A stored reply counts by itself while its file is there. One that couldn't be stored counts once the person saved it. When the file is gone, the program asks again |
| `deleteTheReply` | Delete asks, then removes the reply's file; the record keeps its three lines (open, answer, close). Without a file it still asks whether the reply may be lost |
| `archiveHoldsNoReply` | The reply's one file lies outside the song, and the portable archive and the song's folder don't hold it |
| `apiReplyIsOnlyInItsOwnFile` (was `apiReplyIsStoredNowhere`) | A refused and a failed reply are each in their own file and in no other: not in the song, not in a record. The next send asks nothing, and the first file stays |
| `briefReplyIsNamed` | The brief part names the file and opens its folder, as for Claude Code |
| `unsavedBriefReply` | When the write fails, the brief part offers the reply in the window, and no file holds it |

## For whoever joins MG-4365 (withdrawn consent) next

Git names conflicts in `api_verb_route.h` and `api_verb_route.cpp`:

- `Options`: keep both, MG-4365's `consentStore` and MG-5231's two test seams.
- `grantConsent`: keep MG-4365's lines, but write the file with `writeTextAtomic(pathToUtf8(file), ...)` as MG-5231 does, not with
  `file.string()`. Otherwise the consent can't be stored where the user folder has letters such as "ü".

## What can still lose a paid answer, or hide it

1. The program or the PC stops while the answer is still arriving, or in the short moment before its file is complete. The part
   that came is lost. The opening notice names the request.
2. The file can't be written after the answer came (a full disk). The answer is only in the window. Closing asks first; a crash
   loses it.
3. The program stops between the used mark and the stored song. The answer is on the disk as `….used.txt`, but it isn't offered
   again.
4. The window **New song with AI**: its answers are on the disk, but nothing offers them again, because that window's temporary song is
   never opened again. Songs without a song folder: only the folder is named.
5. A refused or cut-off answer comes back once. Afterwards it stays on the disk as `….used.txt`, and nothing names it. The same
   holds for an answer to Ask and a declined one, once it has been shown.
6. User folders with letters outside the Windows code page (Chinese letters on a western Windows, for example): no request goes
   out there, so nothing is paid or lost.
7. Deleting the song's AI exchanges deletes its stored answers too, also paid ones that weren't used. The question before it says
   so, and so will the guide (A1). When one of the files can't be deleted, nothing says so and it stays on the disk.
8. A whole answer that the panel's check refused stays unused and comes back at every opening until the person deletes it. An
   older unused answer then waits behind it; the status line counts it and names the folder. The same holds for the first chart
   with errors, when a Write needed a repair request, and for an edit request that the AI declined after the person had pressed
   Cancel, because its kind isn't looked at then. MG-5284.
