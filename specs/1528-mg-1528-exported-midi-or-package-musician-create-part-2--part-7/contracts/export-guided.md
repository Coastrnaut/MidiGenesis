# Contract: `midigenesis export-guided FILE --dir DIR`

FILE: `.mgproj` or `.mid` (as other legacy commands). DIR: the parent folder (the studio's Folder field); files go to
`DIR/<name>/`.

Standard output, in order:
1. One line per question: `<text>? [Y/n]` (default yes) or `<text>? [y/N]` (default no). Answers read from standard
   input: `y`, `yes`, `n`, `no` (any case) or empty = default. Another answer prints `please answer y or n` and asks
   again; after 3 refusals the command exits 2 and writes nothing. End of input = default.
   Section clips on a song without sections: also prints `The song has no sections.`; the answer counts as no.
2. `Name [<default>]:` where default is the file-safe song title (`Untitled` when empty).
3. The plan: `will write <relative>` or `will replace <relative>` per file.
4. When files exist: `Replace <n> existing files? [y/N]`; no or end of input: `cancelled: nothing was written`, exit 1.
5. `wrote <relative>` per written file; `audio: <error>` when audio rendering failed.

Exit codes: 0 written; 1 cancelled or export error (`error: <code>: <message>` on stderr); 2 usage.
Nothing selected: `Nothing is selected to export.` on stderr, exit 1, nothing written.
