# Research: MG-4448

- **R1 Where the answer is kept**. Decision: in `UnfinishedAction`, which the window already holds for MG-4400. Rejected: a file next to the
  song (the text of a reply is stored only as today, and the same disk may be the one that fails); a new service for the whole studio (one window owns the action).
- **R2 Retry through the same checks**. Decision: the answer is judged and stored on the version it was made for. Staging refuses a task that isn't
  Running (`collaborative_mode.cpp:162`), so a late answer joins a waiting task without staging again, and gets its own task when the first is decided.
  To check first when building: that Approvals lists every stored candidate of a waiting task, as it does for the second of two answers today.
- **R3 A copy in a file is no storing**. Decision (2026-12-25, research's sentence): "Copy the answer" and "Save to file...", both only by the person's
  press. MG-4260's box isn't reused: there a saved reply counts as safe, because a song text can be opened again. The answer of an action
  is a list of changes to one region that the studio can't read from a file, so it stays in the window and closing still asks.
- **R4 The question**. Decision: title and buttons of MG-4399 ("The AI's answer isn't saved", "Discard the answer", "Go back").

**Not reproduced**: read in the code only. T001 shows it.
- **R9 A reply that can't be read**. Decision (2026-12-26, the judge's finding): the window gets the reply's own words in memory and shows them. The song
  keeps only the reason, as for every such reply (MG-4131), and a line in the window says so. A reply without words gets no Copy and no Save.

## Where the fault was read (2026-12-23)

- The answer is dropped at `src/orchestration/contextual_actions.cpp:816-821` (one that can be used) and `:793-796` (a refused one).
- "Not created" comes from `contextual_actions.cpp:830` and `src/gui/context_action_dialog.cpp:325`; "1 more answer arrived" from
  `contextual_actions.cpp:521-524`.
- `mainwindow.cpp:3462-3486` asks the AI verbs and the composer session only.
