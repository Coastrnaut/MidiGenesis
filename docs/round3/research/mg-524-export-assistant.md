# MG-524 Export assistant: research notes

Round 3 research note. Both pages were fetched read-only on 2026-11-30, and the sections named below were read. All claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S606 | Microsoft, Confirmations (Windows desktop design guidelines) | Design concepts; Guidelines: Commit buttons, Default values | Confirm only when the consequences are significant or cannot be undone. Give the information needed to decide, such as which files are involved. Prefer specific or Yes/No buttons over OK/Cancel, and make the safe choice the default for risky actions. | The assistant confirms only when it would replace existing files. The prompt lists those files, offers "Replace files" and "Cancel", and makes Cancel the default. If nothing would be replaced, there is no prompt. | Confirming every export (rejected: routine prompts get clicked through). | `core.export_assistant_standalone` (declined and confirmed overwrite); `test_export_assistant` cancelWritesNothing |
| S607 | Microsoft, Wizards (Windows desktop design guidelines) | Is this the right user interface?; Commit buttons; Summary pages | Use a wizard only for multi-step tasks whose steps must happen in order; otherwise prefer a dialog. Label the commit button with the action. Show a summary when the result is not obvious from the choices. | One dialog shows the choices, the full destination and a list of every file it will write, and its commit button is labelled "Export". | A multi-page wizard (rejected: the four choices do not depend on each other). | `test_export_assistant` dialogDefaultsAndPlan |

Limitations:

- The Microsoft design guidance was written for Windows 7. Microsoft notes that its presentation is dated while the principles still apply.
- The audio previews come from the offline renderer, and nobody has listened to them. Importing into a DAW is optional owner validation (the generated DAW import checklist describes it).
- The assistant reuses the MG-295 production export unchanged through a staging folder. Advanced production options (articulation maps and controller lanes) stay at the production defaults; they remain available in the CLI.
