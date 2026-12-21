# Research: MG-3814

- Decision: an observer with a "go on" answer, as in MG-550's open. Rationale: known pattern, Qt-free. Alternative: a
  cancel flag object (a second channel to keep in step with the progress).
- Decision: a worker thread and a window-modal standard progress window. Rationale: the main window keeps painting and
  cannot edit; `runOffUiThread` cannot be used because it blocks user input, and with it Cancel. Alternative: running
  events between steps on the window's thread (the window stops during each long check).
- Decision: the worker reports to the window only when the step or the whole percent changes, and waits for that report.
  Rationale: at most about 106 updates; Cancel is seen in order. The stop flag itself is read at every report point.
- Decision: cancel after the folder has its name removes it, as a failure in that step does today. Alternative: ignoring
  Cancel there (a person who cancelled would find the folder).
- Decision: weights of the steps: check 0-2%, unpack 2-30%, check the copy 30-50%, read versions 50-85%, create 85-95%,
  finish 95-100%. They are estimates; only their order and that they never go back is promised.
