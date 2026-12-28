# Contract: offering a stored answer again (MG-5284)

## Route (Qt-free, `include/midigenesis/ai/api_verb_route.h`)

- `struct RequestFacts { std::string verb; std::string baseRevision; std::optional<std::pair<int, int>> bars; };`
- `send(..., const RequestFacts& facts = {})`: the opening line carries the facts of data-model.md; no text.
- `bool takeAnswer(const std::string& file)`: unused → taken; false when the file isn't unused (another window has it).
- `bool settleTaken(const std::string& takenFile)`: taken → used.
- `bool giveBackTaken(const std::string& takenFile)`: taken → unused.
- `unusedAnswers(folder, projectId)`: also lists taken files (`taken` true) and the facts; order of plan.md Design 5.
- `std::vector<UnusedAnswer> newSongAnswers(const std::filesystem::path& folder)`: unused and taken answers of new songs, newest
  first.
- `void markSongStored(const std::filesystem::path& folder, const std::string& projectId)`.

None of them sends, books, settles or writes a call record line.

## Window behaviour

| Situation | What the person gets |
|---|---|
| Opening, taken file held by the song | nothing shown; file used |
| Opening, taken file not held | offered like an unused answer |
| Brought-back whole Create or edit, facts known | the normal preview and Apply |
| Edit, song changed since | refused with `candidate.stale`'s words; the answer stays |
| Facts unknown | show, copy, save, delete; the reason in the status line |
| Already held by the song | apply or keep refused: it is in the song already |
| Discard | file used; the panel names where it stays |
| New song window made | newest new-song answer offered; status line with count and folder |
| Read-only window | offered and shown; Apply off with the reason; nothing renamed |

## Words for the owner (defaults, not final; to C:/GIT/MidiGenesis-tmp/closeout/ with the build)

- Brought back, applicable: "An earlier answer from the Claude API (%1) that you didn't use is back. You can apply it as if it had
  just come. Nothing was sent."
- Facts unknown: "An earlier answer from the Claude API (%1) that you didn't use is back. It was asked before the studio kept what it
  was asked for, so it can't be applied; you can show, copy or save it. Nothing was sent."
- Already in the song: "This answer is in the song already. Nothing was changed."
- Discard: "The answer was put aside. Its file stays in %1."
- New song window: "%1 earlier answers from the Claude API for new songs that were never stored weren't used. The newest is shown;
  all of them are in %2. Nothing was sent."
- Read-only: "This song is open read-only, so the answer can't be applied here."
- Read-only, taken answer: "Another studio window took this answer to use it, or the studio stopped while it did. It is shown
  here only; nothing was changed."

Limitations: research R1 (two studios on one song) and R5 (a stop between storing a new song's folder and its mark lists that answer
in both places).
