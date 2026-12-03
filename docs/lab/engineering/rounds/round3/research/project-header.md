# MG-397 Global project header: research notes

Round 3 research note (one file per feature). New sources S720 and S721 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetches). Claims are paraphrased.
Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S720 | NN/g, Visibility of System Status (Harley, 2018) | Knowledge Is Power; Appropriate Feedback; Communication Creates Trust | People need the current state to choose the next step and to know an action worked; hiding or silently changing state erodes trust. | An always-visible header with the saved revision, save state and providers lets the musician judge safety without opening a panel. | Status bar only; dialog per save. | `core.shell_header`, `test_project_header` |
| S721 | Microsoft, Status Bars (Win32 UX guide) | Design concepts; Presentation; Icons; Text | Status bars are easily missed and must not carry crucial information; short text fragments, gerund plus ellipsis for progress, no colour-only emphasis, tooltips for icons. | A save failure is crucial: it goes in the header with Retry; labels are short text with complete tooltips. | Keep only the status-bar badge; icon-only badges. | `core.shell_header` |

## Design summary

`mg::shell::buildProjectHeader` (Qt-free) turns the MG-337 save tracker view, the MG-343 checkpoint view, the document's
revision token, the MG-484 routing table (through `providerBadges` and the MG-483 profile registry) and the number of
running provider requests into six text elements: song, branch (accepted or draft), revision, save state, drafts and
providers. "Saved" appears only when the tracker's state is saved and always names the committed revision (the commit
token, or the committed head); otherwise the last committed head is named as safe ("Not saved - revision 12 is safe",
"Save failed - revision 41 is safe"). Legacy single-file mode never shows a revision number; a read-only second window
says "Read-only". Draft checkpoints are reported as drafts with their UTC time, never as versions. Provider text names
kinds and profile labels only (Claude, Local model, Other provider, Unknown provider), never origins, keys or paths,
and building it contacts nothing.

The Studio 2.0 shell shows the elements as a header row above the workspace tabs (`ProjectHeaderBar`, object name
`projectHeader`) with a Retry save button bound to the existing Edit > Retry save command while saving has failed. The
classic window and its status-bar badge are unchanged.

## Limits

Automated evidence only: the state table, random tracker sequences and a real temporary workspace. No usability claim;
no owner walkthrough was run.
