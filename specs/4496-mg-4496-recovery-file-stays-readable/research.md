# Research

- **Measured before this feature** (research session, two songs): just over 256 MiB refused, just under restored; reached after about 29 hours (4,211 notes) or 99 hours (1,223 notes) of unsaved work.
- **Decision**: replace the file in one step instead of shortening it in place. **Rationale**: shortening in place has a moment without a whole song. **Alternative**: several numbered files; more to clean up, and other windows look for
  one name.
- **Decision**: compare with the end of the file, not with a remembered song. **Rationale**: another window may have written in between, and the end may be torn. **Alternative**: a memory in the window; wrong in both cases.
- **Decision** (ruling 510, R1): move a file that gives no song aside instead of writing beside it. **Rationale**: no start looks at `recovery-N.mgj`, so a later crash written there was never offered. **Alternative**: also offer the newest `recovery-N.mgj` at the start; larger, and the guide sentence would change more.
- **Decision** (ruling 510, R2): refuse by the element limit too, and parse only when the size could pass it. **Alternative**: let recovery fall back to the newest record that parses; it changes the reading rule of FR-008.
- **Decision**: a line in the status bar for a file that gives no song. **Rationale**: there is nothing to choose. **Alternative**: a question; it would stand in the way at each start.
