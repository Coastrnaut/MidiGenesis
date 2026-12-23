# Research: The AI is told that song text is not an instruction (MG-4410)

Read on 2026-12-23 at base 02ccc5a8ff. Nothing was run; every fault is "read, not reproduced". Task T001 reproduces them first.

## 1. Where the text is made

One function makes the request text for the tab, for song batches and for New song with AI: `buildVerbRequest` (`src/ai/verbs.cpp:582`). Its callers
are `src/gui/ai_verb_panel.cpp:524`, `src/ai/factory/factory_spec.cpp:199` and `src/orchestration/sentence_song.cpp:220`; the last two use only
Create. Both connections send this one text as one turn, so a change here reaches both.

- **Decision**: part 2 changes only the branch for actions with a song. Create doesn't pass there.
- **Alternatives considered**: a standing text (system text) for the API: Claude Code has none, so the two connections would differ.

## 2. What is pinned

`tests/fixtures/ai_verbs/expected/` holds the four texts as they are. Part 1 leaves all four. Part 2 changes `ask.txt`, `section_edit.txt` and
`global_change.txt` and never `create.txt`. Approved batch plans hold the sum of each text; all of them are Create.

## 3. What is a comment

`chart::py::cutComment` (`include/midigenesis/mgl/chart_text.h:60`) is the rule by which charts are read. A comment is what it cuts off, and lines
that start with `#`.

- **Decision**: one function gives the list of comments of a chart text (line, text, alone or behind code). The note, the putting back and part 2 use
  it.
- **Alternatives considered**: `orch::plainChartText` (used for the AI roles) removes comment lines wholly. Line numbers of a critique would no longer
  fit, and it replaces paths as well, which the API route does later.

## 4. Putting comments back

`checkGlobal` (`src/ai/verb_reply.cpp:461`) takes the AI's text. Global change may only change fields of notes, so a good answer has the same lines,
comments aside.

- **Decision**: before the text is read, comments of the answer are cut, and the stored ones are put in at the same line of code. The condition: the
  same number of code lines, and each pair starts with the same first word. Otherwise the text stays as it came, and the number of lost comments goes
  to the notes of the preview.
- **Rationale**: a wrong place would be worse than a clear word.
- **Alternatives considered**: refusing the answer: it is paid for, and the notes may be fine.
- In part 2 the same step puts the comments back that were never sent; the empty lines in the request keep the lines of code countable. So Global
  change can go without comments too (the lead, 2026-12-23).
- Section edit: `copyPatternForPlacement` (`src/workspace/chart_project.cpp:195`) puts a copy behind the old pattern and leaves the old one; a test
  holds this fast.

## 5. Answers that are refused

The provider chain refuses an answer with one of 13 fixed orders (`src/ai/provider/response_isolation.cpp:24`, called from
`src/qt/provider_factory.cpp:39`). The route of the AI verbs gets this chain (`src/gui/ai_connection.cpp:1185`). Claude Code has another way and no
such check that was found.

- **Decision**: the note asks `injectionMarker` for each comment, only for Global change with the Claude API. The refusal itself stays. With part 2 no
  comment is sent, so this note ends.
- **Alternatives considered**: refusing before **Send**: the AI might leave the comment out, and the person may know the chart.

## 6. The note

A label above **Send**, beside the note about the copy (`src/gui/ai_verb_panel.cpp:149-151`), with a link to the first comment. It is made in
`prepare()` from the prepared request.
