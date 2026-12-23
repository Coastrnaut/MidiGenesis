# Contract: role model change in the revision request panel (MG-3945)

- Area: `QLabel` object name `revisionRequestModelChange`, accessible name "Role model change", word wrap, directly
  above the payload preview.
- `previewText()`: provider route with a candidate whose detail can be read -> area = core line or ""; offline route or
  no candidate -> "".
- `modelChangeText() const` (new, read-only): the area text.
- Send (from `submit()` on the provider route, and `resend()`): line for the saved request; not empty and not equal to the
  area -> area = line, status = the gate wording, return false, no consent call, no dispatch, no sender call.
  Otherwise unchanged behaviour.
