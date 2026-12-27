# Data model: MG-4465

- **File boundary** (window only): an Undo position, or none. Set by `detachPath()`; forgotten by File > Open, File > New, and when the history drops that
  step. Rule: a step crossing it clears the file of the song shown; nothing sets the file back except Save As or Open.
No stored data changes; the project file format is unchanged.
