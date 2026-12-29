# Contract: offering a stored answer again (MG-5284)

## Route (Qt-free, `include/midigenesis/ai/api_verb_route.h`)

- `struct RequestFacts { std::string verb; std::string branch; std::string baseRevision; std::optional<std::int64_t> occurrence;
  std::vector<std::string> lanes; std::optional<std::pair<std::int64_t, std::int64_t>> ticks; std::vector<std::string> fields;
  std::string dialect; };` (verb `create|ask|section_edit|global_change|brief`)
- `send(..., const RequestFacts& facts = {})`: the opening line carries the facts of data-model.md; codes and numbers, no text, no path.
  `resend(...)` copies the facts of the first opening line of the call it resends onto its own opening line (none there: none).
- Every function below names one answer by its key and its own name `api-call-<n>[-k]` (`answer`), never by the call alone: a call
  number can come again after a lost record, and then `api-call-7.txt` and `api-call-7-2.txt` lie side by side (V2). The claim
  follows the key and that name.
- `TakeResult takeAnswer(const std::filesystem::path& folder, const std::string& key, const std::string& answer, std::int64_t* takenAt =
  nullptr)` with `enum class
  TakeResult { Taken, NotUnused, NotMarked, NotRenamed }`: first marks the studio as running (MG-5306's `markStudioRunning`, which
  now says whether it worked); `NotMarked` when it can't, and nothing is taken (N1). Then one rename unused →
  `api-call-<n>[-k].<ms>.taken.txt`, the take time in the name: the later of now and this studio's own mark, so a clock set back does
  no harm (N9), and later than any earlier take of this answer by this studio; `takenAt` gets that time (M1). `NotUnused` when the file isn't unused (another window has it); `NotRenamed` when it is unused but the system refused
  the rename (V4). For a song with a folder a failed mark or rename never stops the answer from being kept or applied (FR-009).
- `bool settleTaken(folder, key, answer, takenAt)`: taken → used.
- `bool giveBackTaken(folder, key, answer, takenAt)`: the taker's own give-back, at once, after a failed Apply or a window closed
  without storing (N2): taken → unused.
- Both touch only the taken file of exactly that take time: the one this window made, or `takenAt` from the list for a file found
  taken (-1: a taken name without a readable time). So a late give-back never undoes another window's later take of the same answer
  (M1).
- `bool giveBackFoundTaken(folder, key, answer)`: a file found taken: taken → unused, in this order: look at the file and read the take
  time from its name, then look at the running studios (MG-5277's `earliestRunningStart`, **this studio included**, V1), then rename
  exactly the file that was looked at. A new song's answer, and an answer whose record can't be read (treated as a new song's; so is a
  missing or empty record and one with a damaged or newer line, M2), is
  given back only when every studio running at its take time has ended; otherwise, when that can't be told, or when the take time
  can't be read from the name, false and it stays taken. A song's answer with a folder is guarded by the song's lock and given back.
- `unusedAnswers(folder, projectId)`: also lists taken files (`taken` true, `takenAt`, -1 when the time can't be read), the key, the
  answer's own name (`answer`) and the facts. A file gets the state and the facts of a request only when its text's sha256 equals the
  sha256 on that request's answer line; otherwise both are unknown (state empty, `factsKnown` false) (V2). `factsKnown` is true only
  when the opening line holds every fact its verb needs (FR-004); with one missing the facts read are still given, `factsKnown`
  false. The order of plan.md
  Design 5 is decided in the window after the check.
- `std::vector<UnusedAnswer> newSongAnswers(const std::filesystem::path& folder)`: unused and taken answers of new songs, newest
  first, under the same sha256 rule (V2); `storingIn` holds the id of an incomplete `song-stored` mark, empty when there is none.
- `UnreadAnswers newSongAnswersUnread(const std::filesystem::path& folder)` with `struct UnreadAnswers { std::size_t count; std::string
  folder; }`; `markUnreadable` is true on an answer whose key's `song-stored` mark is there but can't be read or says neither step:
  it is never taken for "no mark", so the answer is shown with Apply off and the reason. The answers left out above because their key's call record is missing, can't be read, or has a damaged or newer line
  (it may be another song's). Never offered; the New song window names their count and folder in the status line (T024).
- `std::vector<UnusedAnswer> storedSongAnswers(const std::filesystem::path& folder, const std::string& songId)`: the unused and taken
  answers of every key whose completed `song-stored` mark names `songId`, newest first, under the same rule: how a stored song finds
  the answers of the new song it was through its mark.
- `Status markSongStoring(folder, key, songId)` and `Status markSongStored(folder, key, songId)`: the two steps of the `song-stored`
  mark; only the id, no path. A mark that names another song, or can't be read, is never replaced while its key still has a taken
  answer (`route.api.mark_refused`); the same id may be written again.
- `answerName` knows `.<ms>.taken.txt`, and also a taken name whose time can't be read (`api-call-<n>[-k].taken.txt`, or anything
  but digits between the name and `.taken.txt`); its take time is then unknown (V3). So `forgetAnswers` removes both, and
  `answerOnDisk`, `giveBackNeverSent`, `resendRefusal` and `storeAnswer`'s name check see both.

None of them sends, books, settles or closes; the only record line is MG-4803's kept line (`recordAnswer`), written by the window; no
closing line is written (N6). `openCallsInKey` lets a booked call with a kept line leave the open list also
when its file is stored; its amount stays booked (ruling 498). For a file whose text doesn't match its answer line no kept line is
written: it would land on the newer call (core reading).

## Window behaviour

| Situation | What the person gets |
|---|---|
| Opening, taken file held by the song | nothing shown; file used; kept line `in_song` |
| Opening, taken file not held | offered like an unused answer (a new song's only when the give-back rule allows) |
| Opening, a new song's taken file, not certain that every studio of its take time has ended | stays taken; only shown there, with the reason (US3 scenario 4) |
| Opening, any brought-back answer that can be applied | only checked and shown; nothing kept, taken or written |
| Apply on a new song's answer, but the studio can't mark itself as running or the rename is refused | nothing taken; the window says so (N1, V4) |
| A fresh edit of a song with a folder whose mark or rename fails | the candidate is stored as today; the next opening finds the answer held (FR-002, V4) |
| The song or the songs folder is there but can't be read (damaged, in use, drive not connected) | the `song-stored` mark is left as it is; the answer is shown, Apply off, and the window says why |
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
  is in %2. Nothing was sent." More: "%1 earlier answers from the Claude API for new songs you didn't save weren't used. One is shown.
  The first is in %2. Nothing was sent." None shown: "%1 earlier answers from the Claude API for new songs you didn't save weren't
  used. The first is in %2. Nothing was sent." (%2 the first answer's folder; reader's last look)
- Main window, several: "%1 earlier answers from the Claude API weren't used. One is shown. The first is in %2. Nothing was sent."
  (none shown: without "One is shown."; the best one is shown, FR-007)
- A brought-back Create refused because the song changed after the opening: "The song changed after the preview, so nothing was
  written. Open the song again to get this answer back." (reader's wording; never "prepare again", which would mean paying again); in
  the New song window, which has no song to open: "... Open this window again to get this answer back."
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
- A new song's answer another window may be using: "Another New song window or another studio may be using an earlier answer for a new song (%1). It is
  left alone for now. Close all studio windows and start again to get it back." (the reader's wording, third reading: this studio too, V1)
- Kind, place and time (FR-003), for example: "Section edit, Chorus 2, drums, asked 28 December 14:05." (Create: "Create, asked …";
  Global change: "Global change, tempo and key, asked …")
- What wasn't checked (N7): "Not checked: whether it does what you asked for. Your request isn't stored with this answer."
  **(privacy, owner's yes: it says the request isn't stored with the answer; the reader's wording, third reading)**
- A new song's answer only: the studio can't mark itself, or the rename is refused (N1, V4): "This answer can't be used right now. Nothing was changed. Try again,
  or start the studio again."
- A song that can't be read (%1 its folder): "This answer may already be in a song that the studio can't read right now (%1), so it
  can't be applied. You can show, copy, save or delete it. Nothing was changed. Close other programs that may be using the song, or
  connect its drive, and open this window again. If the song was made by an older or newer MidiGenesis, open it once in the studio."
  (the reader's wording, core reading and window reading; the song id is never shown)
- The songs folder can't be read (%1 the folder): "This answer may already be in a song, but the studio can't read your songs folder
  right now (%1), so it can't be applied. You can show, copy, save or delete it. Nothing was changed. Connect the drive, or choose the
  folder again, and open this window again." (the reader's wording, core reading)
- The `song-stored` mark can't be read: "The studio can't tell whether this answer is already in a song, so it can't be applied. You
  can show, copy, save or delete it. Nothing was changed." (builder's default, for the reader)
- New song window, answers whose record is missing or damaged (%1 how many, %2 the folder): "%1 earlier answers from the Claude API
  can't be offered here, because their record of requests is missing or damaged. They are in %2. Nothing was sent."
  For one answer: "An earlier answer from the Claude API can't be offered here, because its record of requests is missing or damaged. It
  is in %1. Nothing was sent."
  (the reader's wording, window reading; **privacy**: it says where text stays)
- New song window, an answer file that can't be opened (MG-5231's words): "An answer of an earlier Claude API request can't be read
  (%1: %2). Nothing was sent."
- "Put aside", when the pointer rests on it: "Put this answer aside. It won't be offered again; its file stays until you delete it."
  **(privacy, owner's yes: it says the file stays)**

Also about privacy: Decision 1 in wording-gate-12 changes here (the file is renamed only once the song holds it; a brought-back answer
can be applied), and the opening line gets new facts; the guide's privacy page says so (T026): "The record of requests also holds which action asked,
the branch, the version, the bars, the lanes, what was allowed to change and the chart's format. It holds no text." (the reader's
wording, third reading) **(privacy, owner's yes)**
