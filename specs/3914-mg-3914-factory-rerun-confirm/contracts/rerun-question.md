# Contract: rerun question (MG-3914)

- Asked only for an uncertain cell, once per Rerun press, before any send.
- Title: "Rerun an uncertain cell?"
- Text: "Cell N started a send and has no outcome. The first try may already have been sent and used allowance; check
  the account before you rerun. Rerun cell N now?"
- Buttons Yes and No; No is the default. No: `rerunSelected()` returns false with code `factory.rerun_cancelled`, nothing
  sent. Yes: the cell is launched once as its next attempt.
