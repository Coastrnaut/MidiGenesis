# Research: Ctrl+C ends a song factory run

- **Decision**: the first press sets `RunControl::stop` of MG-4852.
  **Rationale**: the runner looks at it before the checks of a song, right before the start, and in the wait for a reset.
  **Alternatives considered**: writing the STOP file. It would stay in the folder, so the same command would be refused until `factory
  resume`; and an interleave has several folders.
- **Decision**: Claude Code and the short questions to it start in a process group of their own.
  **Rationale**: Windows sends Ctrl+C to every program of the console; a program started with `CREATE_NEW_PROCESS_GROUP` ignores it. On Linux
  and macOS a group of its own isn't the terminal's foreground group; MG-3668 does this for the song already.
  **Alternatives considered**: a hidden console for the child (`CREATE_NO_WINDOW`); it hides the program from the closing of the window, too,
  and changes more than the key.
- **Decision**: "end now" is a flag that the Claude Code runner looks at every 50 ms, and a time limit of 8 s (4 s when the window closes)
  after which the program ends anyway.
  **Rationale**: the record is written in the usual way and says what happened. Windows allows a closed window about 5 s. If the limit is met,
  the attempt stays "sending" on record, and the next look calls it uncertain (MG-3669).
  **Alternatives considered**: ending the program directly. On Linux and macOS Claude Code would go on by itself.
- **Decision**: a third press ends the program at once.
- **Decision**: the key also works when the caller had switched Ctrl+C off (Windows passes that on to children); on Linux and macOS a signal that
  was set to be ignored stays ignored, as after `nohup`.
- **Decision**: no handler for the autonomy loop, the judge and the campaign. See the table in [spec.md](spec.md).
