# Research: MG-2967

- **Decision**: put the occurrence into the existing shared range. **Why**: the timeline, loop and scope tools already read it.
  **Rejected**: a new highlight layer (a second way to show the same thing); moving the playhead (it would change what plays).
- **Decision**: correct the map rows in the same change. **Why**: they are the documentation of where a person finds the
  panel, and they are wrong since MG-395.
- **Decision**: test in the window. **Why**: both missing links were invisible to the panel tests.
