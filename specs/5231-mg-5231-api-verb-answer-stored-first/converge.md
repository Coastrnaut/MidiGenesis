# Converge: how MG-5231 was joined with MG-5239 and MG-5268

**Written by**: the builder of the join, not an outside reader. The outside reading of the joined state is still open.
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
- **One fault found while reading, fixed** (FR-017, last part): when the song of an applied answer could not be stored after
  all, or a brief's song could not be applied any more, the answer kept its used mark and was not offered again. The mark is now
  taken back. Test: `markTakenBackWhenTheSongIsNotStored` in `test_api_verb_route`.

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
5. A refused or cut-off answer comes back once. Afterwards it stays on the disk as `….used.txt`, and nothing names it.
6. User folders with letters outside the Windows code page (Chinese letters on a western Windows, for example): no request goes
   out there, so nothing is paid or lost.
