# Research: MG-4034

- **Where the options are**: `verbs()` in `src/cli/mgl_cli.cpp` (MG-5008). Its `compile` entry has 10 valued options and 4 flags;
  an option not in it is refused. Decision: the check reads that entry. Alternative: a hidden command that prints the list; rejected,
  a new public word for a test only.
- **Where the texts are**: `writeMglUsage` in the same file; the code block of `docs/mgl/README.md`.
- **Explained**: the option stands outside the command lines. A command line is the first line of the entry or text in square brackets.
- **Meaning of the two lead options**: `include/midigenesis/generators/math.h` (MG-760) and `include/midigenesis/mgl/compiler.h` (MG-1539).
