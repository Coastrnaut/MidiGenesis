# MG-401 Command palette: research notes

Round 3 research note (one file per feature). New source S725 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetch). S380 (NN/g heuristics) and the MG-527
Windows keyboard sources were registered earlier. Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S725 | Microsoft, Windows Terminal Command Palette | Invoking the command palette; Nested commands; Hiding a command | The palette shows the actions that can be run; it opens with a rebindable shortcut and is built from the action and key-binding definitions. | A palette built from the same action objects as the menus lists every command and runs it exactly as its menu, with no second command path. | Hand-maintained command list; menu-only discovery. | `core.shell_palette`, `test_command_palette` |

## Design summary

Tools > Command palette... (Ctrl+K, the command search key named by the MG-309 information architecture; rebindable in
the MG-527 editor) opens a popup in both shells. Its entries are the window commands of the MG-527 keyboard action
map (studio2 shell commands are menu actions too), each with its menu path, keyboard path and current availability
(action enabled and visible; dispatcher commands also need the dispatcher's consent). `mg::shell::searchPalette`
(Qt-free) ranks entries for a query by label, music-term aliases (40 commands, more than 30 terms, e.g. bounce,
regen, cycle, piano roll), menu path and in-order letters; available entries always come first. Enter runs the
selected entry through the same QAction as its menu (dispatcher commands with source "search"); an unavailable entry is
never run and the reason is shown. Escape closes and returns focus. Ranking is deterministic; nothing is stored.

## Limits

Automated evidence only (ranking table, 22 music-term queries, keyboard-only Qt tests). No usability claim.
