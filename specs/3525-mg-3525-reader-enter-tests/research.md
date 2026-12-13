# Research: refusals and Enter

- A message length is checked before its bytes are read, so 3 bytes of length are enough. The latest time is 2^40 ticks and the longest step
  2^28 - 1, so 4097 events of 6 bytes pass it: 24.6 kB.
- Decision: the same three files go through the lenient way. Rationale: MG-1604 promises that it never weakens a limit.
- On Windows and Linux a list reports Enter as "activated" when no row editor is open; on macOS it starts editing instead (MAC-RUN-011).
- Decision: call the existing helper in the four lists. Alternative: a filter for the whole program; rejected, it would change lists nobody looked at.
- The command palette also has such a list, but the keyboard focus stays in its search field, which handles Enter itself.
