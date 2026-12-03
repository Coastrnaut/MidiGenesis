# MG-465 Composer accessibility: research notes

Round 3 research note. New source S833, read live on 2026-12-01 as a read-only page fetch (register:
`docs/lab/engineering/research/sources.json`, `docs/lab/engineering/research/source-register.md`). Reused without new entries: S781 (Windows keyboard
conventions as used by MG-539..541), S723 (dock consolidation), S310 (Amershi et al.).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S833 | W3C, Understanding SC 4.1.3 Status Messages (WCAG 2.2) | Intent; Examples; Techniques A-C; note on accessibility APIs | Results, waiting, progress and errors that do not move focus must be programmatically determinable; applies through accessibility APIs. | Composer outcomes (offline choice, refusal, read errors) are posted to the MG-537 alert center (polite results, assertive refusals) and stay as status text. | Focus a dialog per outcome; visual status only. | `test_composer_accessibility.cpp` alert history, focus unchanged. |
| S781 | Windows keyboard conventions (reused) | Access keys | Access keys are unique within their scope; Alt plus a menu-bar letter opens that menu. | No composer access key equals a menu-bar access key; unique per tab. | Leave clashes (the menu stops opening while the tab is visible). | Live menu-bar comparison per tab. |
| S723 | Dock consolidation (reused) | Merged composer dock | One composer place keeps the window navigable. | Composer panels are AI composer tabs, not new docks or View commands. | One dock per panel. | Tab order equals the catalogue. |

Design notes: the Qt-free catalogue (`midigenesis/shell/composer_access.h`) lists the composer tabs and the prompt,
approval, progress and error controls; the GUI test walks the live Studio 2.0 window against it, runs the MG-529 naming
scan per tab, checks Tab never traps and compares access keys with the live menu bar. Workspace-bound panels are created
lazily per attached song workspace.

Limitations: automated offscreen checks only; no Narrator session was performed (owner walkthrough, MG-540). Captions
that had no free letter keep no access key; their fields remain reachable by Tab and are named through their label buddy.
