# Research: piano roll keys in the keyboard lists

- Decision: append `fixedKeyRows()` to the dialog. Rationale: one list feeds the reference, the dialog and (through the test) the
  document. Alternative: register K, J and Ctrl+Shift+D as remappable bindings; rejected because the roll handles them in its key
  handler and remapping would need a new mechanism (MG-1577 is about remapped keys).
- Decision: fixed rows carry no binding id. Rationale: `KeyActionMap::find` then never returns them, so Assign, Clear and Reset
  cannot touch them; the dialog says why.
