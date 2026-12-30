# Contract: an edited candidate of a model

- **Keep** (`Edit as child` or `midigenesis_ws candidate edit`): same refusals and same output as before. The kept child records `editedBy`
  when its parent is a model's work or records `editedBy` itself.
- **Apply**: a version of the person, kind approval, label `<label> [candidate <id>]`, provider `candidate.edited` with the model.
- **Undo, redo, restore**: unchanged; the notes that come back bring their marks.
- **History and `studio revision show`**: show the stored author (the person) and the provider `candidate.edited` with the model.
- **Export with the AI mark on**: the mark names the model.
- **A build without this feature** reads the version as a model's work applied by the person: all changed notes "AI". It reports no damage.
- **A build without this feature and a kept child**: it doesn't know `editedBy` and passes over it. The child is listed as an ordinary kept
  candidate, not as damaged, and can be applied, discarded or edited there. Applied there, the version is the person's with no provider; the
  child's record keeps `editedBy`, so a build with this feature, opened later, still marks the model's notes in the roll.
- **`midigenesis_ws candidates`**: unchanged. A child with a malformed `editedBy` is listed as damaged, `candidate.record`.
