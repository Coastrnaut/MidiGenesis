# Data model: MG-4165

- **Context route info** (what the action window receives): seam (empty = none), provider profile id, model, mock flag,
  and new: the reason no route can be used (empty when there is one). The reason is the connection's own sentence.
- **Candidate**: unchanged (MG-4048): stored before display, naming its provider profile id ("pp_" + 16 hex).
- No stored data changes.
