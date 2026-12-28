# Contract: offering a stored answer again (MG-5284)

## Route (Qt-free, `include/midigenesis/ai/api_verb_route.h`)

- `struct RequestFacts { std::string verb; std::string branch; std::string baseRevision; std::optional<std::int64_t> occurrence;
  std::vector<std::string> lanes; std::optional<std::pair<std::int64_t, std::int64_t>> ticks; std::vector<std::string> fields;
  std::string dialect; };` (verb `create|ask|section_edit|global_change|brief`)
- `send(..., const RequestFacts& facts = {})`: the opening line carries the facts of data-model.md; codes and numbers, no text, no path.
- `TakeResult takeAnswer(const std::filesystem::path& folder, const std::string& key, std::int64_t call)` with `enum class TakeResult
  { Taken, NotUnused, NotMarked }`: first marks the studio as running (MG-5306's `markStudioRunning`, which now says whether it worked);
  `NotMarked` when it can't, and nothing is taken (N1). Then one rename unused → `api-call-<n>[-k].<ms>.taken.txt`, the take time in
  the name and never earlier than the mark (N9); `NotUnused` when the file isn't unused (another window has it). The claim follows key
  and call, not the file name.
- `bool settleTaken(folder, key, call)`: taken → used.
- `bool giveBackTaken(folder, key, call)`: the taker's own give-back, at once, after a failed Apply or a window closed without storing
  (N2): taken → unused.
- `bool giveBackFoundTaken(folder, key, call)`: a file found taken by another studio: taken → unused; for a new song's answer only when
  every studio running at its take time has ended (MG-5277's `earliestRunningStart`, own studio left out); otherwise, or when the take
  time can't be read from the name, false and it stays taken.
- `unusedAnswers(folder, projectId)`: also lists taken files (`taken` true, `takenAt`), the key and the facts; the order of plan.md
  Design 5 is decided in the window after the check.
- `std::vector<UnusedAnswer> newSongAnswers(const std::filesystem::path& folder)`: unused and taken answers of new songs, newest
  first.
- `Status markSongStoring(folder, key, songId)` and `Status markSongStored(folder, key, songId)`: the two steps of the `song-stored`
  mark; only the id, no path.
- `answerName` knows `.<ms>.taken.txt`: `forgetAnswers` removes it; `answerOnDisk`, `giveBackNeverSent`, `resendRefusal` and
  `storeAnswer`'s name check see it.

None of them sends, books, settles or closes; the only record line is MG-4803's kept line (`recordAnswer`), written by the window; no
closing line is written (N6). `openCallsInKey` lets a booked call with a kept line leave the open list also
when its file is stored; its amount stays booked (ruling 498).

## Window behaviour

| Situation | What the person gets |
|---|---|
| Opening, taken file held by the song | nothing shown; file used; kept line `in_song` |
| Opening, taken file not held | offered like an unused answer (a new song's only when the give-back rule allows) |
| Opening, a new song's taken file, not certain that every studio of its take time has ended | stays taken; only shown there, with the reason (US3 scenario 4) |
| Opening, any brought-back answer that can be applied | only checked and shown; nothing kept, taken or written |
| Apply, but the studio can't mark itself as running | nothing taken; the window says so (N1) |
| Apply failed, or the New song window closed without storing | the taker gives the file back at once (N2) |
| Brought-back whole Create or edit, facts known, check accepts it | Apply on; Apply gives the normal preview, locks and question before replacing the song |
| Edit, song changed since; branch not open or gone | said at the opening beside the answer; Apply off; the answer stays |
| Facts unknown | show, copy, save, delete; the reason in the status line |
| A check that needs the sentence | shown as not checked; that alone never turns Apply off (N7) |
| A new song's Section edit or Global change | show, copy, save, delete (N3) |
| Check refuses it | shown with the reason only when no usable answer waits |
| Already held by the song | apply or keep refused: it is in the song already |
| Cancel of the result, or "Put aside" | file used; kept line `dropped`; the panel names where it stays |
| Saved to a file | kept line `file` |
| Question or declined answer shown | marked used once shown (ruling 487); kept line `told`; in a read-only window neither (N10) |
| New song window made | newest usable new-song answer offered; status line with count and folder |
| Read-only window | offered and shown; Apply off with the reason; nothing renamed or written |

## Words for the owner (defaults, not final; to C:/GIT/MidiGenesis-tmp/closeout/ with the build)

Neither consent words nor words before a Send. Two speak about privacy and wait for the owner's yes before the join: **Discard** and
**New song window** (they say where text of the person's work stays on the disk). The others go to the owner as defaults.

- Brought back, applicable: "An earlier answer from the Claude API (%1) that you didn't use is back. You can review and apply it.
  Nothing was sent."
- Facts unknown: "An earlier answer from the Claude API (%1) that you didn't use is back. The studio didn't record what it was asked
  for, so it can't be applied. You can show, copy, save or delete it. Nothing was sent."
- Already in the song: "This answer is in the song already. Nothing was changed."
- Discard **(privacy, owner's yes)**: "The answer was put aside and won't be offered again. It stays as plain text in %1 until you
  delete it."
- New song window **(privacy, owner's yes)**: one: "An earlier answer from the Claude API for a new song you didn't save is back. It
  is in %2. Nothing was sent." More: "%1 earlier answers from the Claude API for new songs you didn't save weren't used. One is shown;
  all are in %2. Nothing was sent."
- Read-only: "This song is open read-only, so the answer can't be applied here."
- Read-only, taken answer: "Another studio window may be using this answer. It is only shown here; nothing was changed."
- A brought-back Question: "An earlier answer from the Claude API to your question (%1) is back. It is shown this once; copy or save
  it if you want to keep it." (the reader's wording)
- Refused by the check: "An earlier answer from the Claude API (%1) is back, but it can't be applied: %2. You can show, copy, save or
  delete it." (%2 is a plain reason, never a code; the reader's wording)
- Edit whose song changed: "The song changed since this answer, so it can't be applied. You can show, copy, save or delete it."
- Branch not open: "This answer was made for another branch of the song (%1), so it can't be applied here. You can show, copy, save
  or delete it." (%1 is the branch's name, while the branch exists)
- Branch gone: "This answer was made for a branch that this song no longer has, so it can't be applied. You can show, copy, save or
  delete it." (the reader's wording)
- A new song's answer another studio may be using: "Another studio window may be using an earlier answer for a new song (%1). It is
  left alone for now. Close the other studio windows and start again to get it back." (the reader's wording)
- Kind, place and time (FR-003), for example: "Section edit, Chorus 2, drums, asked 28 December 14:05." (Create: "Create, asked …";
  Global change: "Global change, tempo and key, asked …")
- What wasn't checked (N7): "Not checked: whether it does what you asked for, because the studio doesn't keep your request."
  **(privacy, owner's yes: it says the request isn't kept)**
- The studio can't mark itself (N1): "This answer can't be used right now. Nothing was changed. Try again, or start the studio again."
- "Put aside", when the pointer rests on it: "Put this answer aside. It won't be offered again; its file stays until you delete it."
  **(privacy, owner's yes: it says the file stays)**

Also about privacy: Decision 1 in wording-gate-12 changes here (the file is renamed only once the song holds it; a brought-back answer
can be applied), and the opening line gets new facts; the guide's privacy page says so (T026).
