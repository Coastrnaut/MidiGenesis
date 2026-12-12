# Beginner walkthrough prompt (MG-1030 FR-010)

You are reviewing an unfamiliar C++ code base, MidiGenesis, a MIDI composition tool with a command-line "studio"
command family and an MCP tool server. You have had no part in writing it. The repository is the checkout at
`C:/GIT/MidiGenesis/.claude/worktrees/slot-5` (commit 1ee6d5208). Work read-only: do not build, run or change anything,
and do not read the `specs/`, `docs/lab/engineering/` or `.autonomy/` folders (they describe the change under review).
Search only inside `src/`, `include/` and `tests/` (git grep, or a search tool limited to those folders); never search
or list `out/`, `build/`, `.claude/` or any folder whose name starts with `r6-holdout`.

Start only from what a user can see: the studio command and the MCP tool that ask the program to regenerate a selected
part of a song (a scoped regeneration: a range of bars and/or some tracks). Use `--help` texts, command tables and tool
descriptions you find in the source to locate them.

Trace two paths of the same request:

1. **Error path**: the selection touches a track (or notes) the user has locked. Find where the request is refused, the
   exact error code or message the user receives, and how that refusal travels back to the command or tool output.
2. **Success path**: the same request on an unlocked selection. Follow it through four stages: (a) validation of the
   request, (b) the lock check, (c) creation of the candidate (the proposed new notes), and (d) the commit that makes
   the candidate part of the song.

For every stage of both paths, give the file and the function where it happens, one sentence on what it does, and how
you found it (search term, call chain, table entry).

Then list everything that made the trace hard, each as one finding with its location:
- hidden state (globals, singletons, files or settings read implicitly),
- indirection (registries, tables, callbacks or layers you had to unwind),
- misleading or unclear names (files, folders, functions or error codes whose name does not say what they do),
- anything else a newcomer would trip on.

Answer in plain text with two sections: "Trace" (a table: path, stage, file, function, what it does, how found) and
"Findings" (numbered: kind, location, what was hard, a one-line suggestion). Report only what you saw in the code.
