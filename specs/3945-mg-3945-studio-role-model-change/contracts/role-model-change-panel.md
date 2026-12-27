# Contract: role model change in the revision request panel (MG-3945)

- Area: `QLabel` object name `revisionRequestModelChange`, accessible name "Role model change", word wrap, directly
  above the payload preview.
- `previewText()`: provider route with a candidate whose detail can be read -> area = core line or ""; offline route or
  no candidate -> "".
- `modelChangeText() const` (new, read-only): the area text.
- `submit()` on the provider route: after the existing no-candidate and no-sender refusals, and before its own preview
  refresh and the save, line for the panel's side; not empty and not equal to the area -> area = line, status = the gate
  wording, return false; nothing saved, no consent call, no dispatch, no sender call.
- `resend(id)`: after reading the saved request, line for its side, same rule, before the uncertain-send question.
- Otherwise unchanged behaviour.
