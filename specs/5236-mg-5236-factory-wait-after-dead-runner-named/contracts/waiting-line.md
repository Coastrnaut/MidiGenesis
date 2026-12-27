# Contract: the waiting line

- Where: the error output of `midigenesis_ws factory run`, one line that begins with `note: `. Results on the standard output stay unchanged.
- When: once per usage reading, after 5 seconds of waiting for the turn, or for a reading that another run has started and not ended.
- Not: during the pause of 60 seconds after a failed reading, before the 5 seconds are over, or when the lock file cannot be made.
- Text (a proposal, waits for the owner): `note: Waiting for another Claude Code usage reading on this computer to end. No further song is sent meanwhile. Lock file: PATH`
- The part `Lock file: PATH` is left out when no lock file is there. That is so while the run waits for a reading that has ended, but whose end could not be written into the shared record. A reader that died leaves its lock file, so the line names it.
