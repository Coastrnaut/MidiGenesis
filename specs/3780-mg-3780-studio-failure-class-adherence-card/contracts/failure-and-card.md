# Contract: failure class and adherence card (MG-3780)

| id | label | advice | advice sentence |
|---|---|---|---|
| provider | AI service did not answer | retry | Try again; nothing was changed in the song. |
| too_long | Request too long | shorten | Shorten the description or the requested part, then try again. |
| brief | Brief cannot be used | fix | Fix the brief (the field the message names), then try again. |
| generation | Generation failed | retry | Try again, or change the seed or style if it fails again. |

- `shell::classifyGenerationFailure(code)` applies the spec's ordered rules.
- `shell::generationFailureText(f)` = `<label>: <advice sentence>`.
- Window: a failed compose job (state not `done`, not `cancelled`) shows status `Compose failed - <text>` and posts one
  notice with `<text>`; `MainWindow::lastGenerationFailure()` returns the class id ("" after a success).
- `shell::adherenceCard(description, song)`: items from `briefAdherenceJson`; `shell::adherenceCardLines(card)`:
  title `Not met in this song (N of M checked items)` (or `Every checked item is met (M items).`), then one line per
  unmet item `<constraint>: asked <requested>, got <actual>` + ` (hard)` when hard. Not runnable -> the single note line.
- Simple page: QLabel `simpleAdherenceCard` (accessible description "Adherence card"; a label keeps its own text as its spoken name), hidden when the description is empty or
  the song has no content (MG-3782 rule), else the lines joined by newlines.
