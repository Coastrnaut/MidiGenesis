# Data Model: MG-2278

No stored data changes. Test-side only:
- Decline path: one of classic {no, esc, close}, workspace {readOnly, esc, close}.
- Oracle result: {bytesUnchanged: bool, offeredAgain: bool}. Pass = both true for every path; planted = bytesUnchanged
  false and reported.
