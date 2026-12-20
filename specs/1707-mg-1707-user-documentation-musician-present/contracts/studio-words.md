# Contract: studio words (MG-1707)

| Word | Definition |
|---|---|
| Create | The page where you describe a song in your own words and make it, with or without AI. |
| Edit | The page where you change the notes and chords of the song. |
| Arrange | The page where you shape the song's sections and tracks. |
| Review | The page where you listen to the song, compare versions and check it before export. |
| Studio | The view that shows the Create, Edit, Arrange and Review pages of the open song. |
| Panels | The view that lists every panel of the studio by task, with what it is for. |
| Simple | The level that shows only the panels needed to make a song. |
| Professional | The level that also shows the detailed panels for editing, analysis and history. |

- `shell::glossaryDefinition(term)`: the definition, or empty for an unknown word.
- `shell::glossaryTooltip(term, hint)`: `definition + " " + hint` (definition alone when hint is empty).
- Tooltips: page tab i -> `glossaryTooltip(<page label>, "(Ctrl+<digit>)")` (Review keeps its "Ctrl+5 opens Review >
  History" note); top tabs Studio and Panels -> `glossaryTooltip(<label>, <existing hint>)`; levelToggle ->
  `glossaryTooltip("Professional", "(Ctrl+Shift+L); the song stays as it is")`.
- Guide: section `## Studio words`, one line per word `- **<word>**: <definition>`, in the order above, nothing else in
  the list.
