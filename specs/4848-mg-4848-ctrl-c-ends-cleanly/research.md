# Research: Ctrl+C ends a song factory run

- **Decision**: the first press sets `RunControl::stop` of MG-4852.
  **Rationale**: the runner looks at it before the checks of a song, right before the start, and in the wait for a reset.
  **Alternatives considered**: writing the STOP file. It would stay in the folder, so the same command would be refused until `factory
  resume`; and an interleave has several folders.
- **Decision**: Claude Code and the short questions to it start apart from the terminal, and with all they start they end together.
  **Rationale**: Windows sends Ctrl+C and the closing of the window to every program of the console. A program started with
  `CREATE_NEW_PROCESS_GROUP` ignores Ctrl+C only. With `CREATE_NO_WINDOW` it has a console of its own that isn't shown, so neither reaches it
  ([process creation flags](https://learn.microsoft.com/en-us/windows/win32/procthread/process-creation-flags),
  [handler routine](https://learn.microsoft.com/en-us/windows/console/handlerroutine)). A job object ends its tree. On Linux
  and macOS a group of its own isn't the terminal's foreground group; MG-3668 does this for the song already.
  **Alternatives considered**: the process group alone, the first choice. Closing the window would then have ended Claude Code before the
  record was written. Ending only the program itself: with an npm install the real program is a child of the one that is started.
- **Decision**: "end now" is a flag that the Claude Code runner looks at every 50 ms, and a time limit of 8 s (4 s when the window closes)
  after which the program ends anyway.
  **Rationale**: the record is written in the usual way and says what happened. Windows allows a closed window about 5 s. If the limit is met,
  the attempt stays "sending" on record, and the next look calls it uncertain (MG-3669).
  **Alternatives considered**: ending the program directly. On Linux and macOS Claude Code would go on by itself.
- **Decision**: a third press ends the program at once, and the groups of the started programs before it. The signal handler reads their numbers
  from a fixed list, since it may not take a lock. On Windows their job objects close with the program.
- **Decision**: presses less than a second apart are one. A held key repeats many times a second and would otherwise end the run.
- **Decision**: SIGTERM is treated like SIGHUP, and a second one does nothing. A closed terminal often sends two.
- **Decision**: the result line in Claude Code's output decides whether an ended song is a result. Claude Code can end with exit code 0 without it.
- **Decision**: the key also works when the caller had switched Ctrl+C off (Windows passes that on to children); on Linux and macOS a signal that
  was set to be ignored stays ignored, as after `nohup`.
- **Decision**: no handler for the autonomy loop, the judge and the campaign. See the table in [spec.md](spec.md).
