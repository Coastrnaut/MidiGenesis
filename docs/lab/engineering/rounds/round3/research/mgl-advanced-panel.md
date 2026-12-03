# MG-464 MGL advanced panel: research notes

Round 3 research note. New source S832, read live on 2026-12-01 as a read-only page fetch (register:
`docs/lab/engineering/research/sources.json`, `docs/lab/engineering/research/source-register.md`). Reused without a new entry: S380 (NN/g usability
heuristics: error prevention, user control and freedom).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S832 | Nielsen (NN/g), Confirmation Dialogs Can Prevent User Errors (If Not Overused) | Guidelines for Confirmation Dialog Design 1-4, 6-7; closing paragraph | Confirm only serious, hard-to-reverse actions; name the consequence; avoid routine confirmations; keep undo. | A compile asks for a specific second Apply only when it would replace hand-edited music or music without an accepted plan; compiling a plan's own output stays one step; undo restores the previous version. | Modal Yes/No on every compile; refusing compiles over hand edits. | `mgl_compile_guard_check.cpp` (48-row table); `test_mgl_advanced_panel.cpp`. |
| S380 | NN/g, 10 usability heuristics (reused) | Error prevention; User control and freedom | Prevent slips; offer undo. | Confirmation bound to the exact dry run, version and seed; any change clears it. | Confirmation valid until used. | Edit, seed and version changes re-arm in the panel test. |

Design notes: the rule is a pure core function (`ws::compileGuard`) so it is shared and tested without the GUI; the
panel keeps the MG-162 preview (labelled "Dry run") and the MG-328 compile path unchanged and only adds the second Apply.
The editor text stays the MG-343 checkpoint draft and is restored when the workspace is reopened.

Limitations: automated offscreen checks; no person used the panel. The guard decides on stored plan state; a hand edit
that happens to equal the plan's output still counts as a hand edit (conservative).
