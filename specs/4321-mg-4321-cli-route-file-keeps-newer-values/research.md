# Research: MG-4321

**R1. How do two programs take turns?** Decision: a lock file beside the settings file, `QLockFile`, waited for at most 5 seconds; a lock left by a program that ended is recognised by its process number, not by its age (`setStaleLockTime(0)`), as for the usage
state in the same source file. Unlike there, a lock that is not obtained is a refusal, never a reason to go on. *Alternatives*: compare the file before storing and try again (two programs can still both pass the check of the cap); one file per setting (another form of
the stored data, unreadable for older programs).

**R2. What is stored?** Decision: each change is a small function on the state that was just read: "set the pause limit", "turn off", "count one". The present copy is replaced by the result. Nothing outside the change can be carried over from an old copy, because
the old copy is not an input. Fields of the file that this version does not know are kept as they are.
Read: `load` adds the log of the file to the log in memory (`:172-173`), before the check of the values that can still refuse the file (`:174`). When the file is read more than once, the log must be replaced, and only after that check; else each look doubles it.

The withdrawal of consents is not among them: MG-4365 stores it in files of its own (lead's decision, 2026-12-23), and its marks in this file are kept as found.

**R3. Which fields did the person touch?** The settings page fills its fields itself, so "differs from the file" is not enough: another window may have changed the file since. Decision: the page marks a field when the person edits it, also back to the same value (the rule
of `docs/guides/ai-composer.md`, "Two windows or programs"), and gives the set of marked fields to the route. Other callers of `setSettings` (tests, the first set-up) name the fields that differ from the state they read. *Alternative*: compare with what the page showed. That
misses a value that the person confirms on purpose.

**R4. Two sends and one last call.** `beforeStart` runs directly before the program starts. Decision: under the lock: read, the full `decideSend`, the row of a proof run, count, store; then let go and start. A call that is counted and then fails to start stays counted, as today.

**R5. Order of the last looks.** Network mode, then the usage hold, then the lock with the rest. The hold has its own files; asking it before the lock keeps the two locks apart, so that they can never wait for each other. A hold that arrives in the few milliseconds after
that is met at the next send.

**R6. The gap of the hold.** Read: `storedUsageHold()` at `:646`, `confirmProgram` at `:656` (`--version`, `--help` twice, `questionMs` 20 s each), then `decideSend`, which knows the typed or read figures but not the stored hold. The planted stand-in can answer
`--version` slowly; the test stores the hold in that time.

**R7. Threads.** A send runs beside the window (`src/gui/cli_send_preview.cpp`, worker thread), and `beforeStart` already changes the state there while the window reads it. With more reading this becomes likelier. Decision: the state is guarded, and `state()` gives a copy. The
places that keep a reference (`src/gui/cli_route_settings_panel.cpp:117`, `src/gui/factory_ask_view.cpp:418`) take the copy.

**R8. Places that only look** (menus, the row of the chosen AI) use the last state that was read; they decide nothing. Prepare, Send and the start read anew. No file watcher: it would add a moving part and still not be a guarantee.

**R9. The file does not read.** Today `load` reports it and the wiring ignores the answer (`src/gui/ai_connection_wiring.cpp:166`): the route is off, and the next change overwrites the file with defaults, the count 0 and no consents. Decision: such a file is left alone; every
change and every send is refused with the file's name and the reason. The person can move the file away. A file that is missing is the default state, with the count this window knows.

**R10. An older program beside the new one.** It stores its whole copy without the lock. Decision: the new one takes the larger of the file's count and its own. Limits and consents cannot be told apart from a wanted change; this is named as a limit, not solved.

**R11. The path of the found program** is stored by itself when a program is found (`setProgram`); it goes the same way as a change of one field, so that a search in one window does not store old limits.
