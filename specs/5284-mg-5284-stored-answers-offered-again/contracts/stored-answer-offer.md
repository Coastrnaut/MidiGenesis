# Contract: offering a stored answer again (MG-5284)

## Route (Qt-free, `include/midigenesis/ai/api_verb_route.h`)

- `struct RequestFacts { std::string verb; std::string branch; std::string baseRevision; std::optional<std::int64_t> occurrence;
  std::vector<std::string> lanes; std::optional<std::pair<std::int64_t, std::int64_t>> ticks; std::vector<std::string> fields;
  std::string dialect; };` (verb `create|ask|section_edit|global_change|brief`)
- `send(..., const RequestFacts& facts = {})`: the opening line carries the facts of data-model.md; codes and numbers, no text, no path.
- `bool takeAnswer(const std::filesystem::path& folder, const std::string& key, std::int64_t call)`: unused → taken, the take time
  beside it; false when the file isn't unused (another window has it). The claim follows key and call, not the file name.
- `bool settleTaken(folder, key, call)`: taken → used.
- `bool giveBackTaken(folder, key, call)`: taken → unused; for a new song's answer only when every studio running at its take time has
  ended (MG-5277's `earliestRunningStart`); otherwise false and it stays taken.
- `unusedAnswers(folder, projectId)`: also lists taken files (`taken` true, `takenAt`), the key and the facts; the order of plan.md
  Design 5 is decided in the window after the check.
- `std::vector<UnusedAnswer> newSongAnswers(const std::filesystem::path& folder)`: unused and taken answers of new songs, newest
  first.
- `Status markSongStoring(folder, key, songId)` and `Status markSongStored(folder, key, songId)`: the two steps of the `song-stored`
  mark; only the id, no path.
- `answerName` knows `.taken.txt`: `forgetAnswers` removes it; `answerOnDisk`, `giveBackNeverSent`, `resendRefusal` and
  `storeAnswer`'s name check see it.

None of them sends, books, settles or closes; the only record line is MG-4803's kept line (`recordAnswer`), written by the window, and
the call's closing line when it has none (ruling 508). `openCallsInKey` lets a booked call with a kept line leave the open list also
when its file is stored; its amount stays booked (ruling 498).

## Window behaviour

| Situation | What the person gets |
|---|---|
| Opening, taken file held by the song | nothing shown; file used; kept line `in_song` |
| Opening, taken file not held | offered like an unused answer (a new song's only when the give-back rule allows) |
| Opening, a new song's taken file, not certain that every studio of its take time has ended | stays taken; named in the status line |
| Opening, any brought-back answer | only checked and shown; nothing kept, taken or written |
| Brought-back whole Create or edit, facts known, check accepts it | Apply on; Apply gives the normal preview, locks and question before replacing the song |
| Edit, song changed since; branch not open or gone | said at the opening beside the answer; Apply off; the answer stays |
| Facts unknown; or a check that can't run without the sentence | show, copy, save, delete; the reason in the status line |
| Check refuses it | shown with the reason only when no usable answer waits |
| Already held by the song | apply or keep refused: it is in the song already |
| Cancel of the result, or "Put aside" | file used; kept line `dropped`; the panel names where it stays |
| Saved to a file | kept line `file` |
| Question or declined answer shown | marked used once shown (ruling 487); kept line `told` |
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
- A brought-back Question: "An earlier answer from the Claude API to your question (%1) is back. It is shown once."
- Refused by the check: "An earlier answer from the Claude API (%1) is back, but it can't be applied: %2."
- Edit whose song changed: "The song changed since this answer, so it can't be applied. You can show, copy, save or delete it."
- Branch not open or gone: "This answer was made for another branch of the song (%1), so it can't be applied here. You can show,
  copy, save or delete it."
- A new song's answer another studio may be using: "Another studio may be using an earlier answer for a new song (%1). It stays
  where it is until that studio ends."

Also about privacy: Decision 1 in wording-gate-12 changes here (the file is renamed only once the song holds it; a brought-back answer
can be applied), and the opening line gets new facts; the guide's privacy page says so (T026).
