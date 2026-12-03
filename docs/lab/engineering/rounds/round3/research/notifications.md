# MG-400 Progress and notifications: research notes

Round 3 research note (one file per feature). New source S724 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetch). S720 and S721 (MG-397) also apply.
Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S724 | W3C WAI, Understanding WCAG 2.2 SC 4.1.3 Status Messages | Definition; Intent; Status Messages Should Not Take Focus | Results, waiting, progress and errors can be reported without a change of context, exposed so assistive technology presents them without moving focus; an error in a dialog is not a status message because the dialog takes focus. | Routine results as focus-free notices and errors as a banner with an accessible alert event inform everyone without modal interruptions. | Message boxes for results; status bar only. | `core.shell_notifications`, `test_notifications` |

## Design summary

`mg::shell::NotificationCenter` (Qt-free) keeps at most 200 notices in memory (view data only). Posting an existing key
coalesces (count + 1). Info and Success notices are routine: never sticky, never a banner. Errors are sticky until their
source resolves them (a save failure resolves when the next version commit succeeds) or the person dismisses them;
unresolved sticky errors are never dropped. The banner is the most severe unresolved notice of at least Warning level.
Error notices carry the MG-313 fields: what happened, what is safe, what is not saved and the actions.

In the Studio 2.0 shell a hub feeds the center from the document's save state, the job manager (one notice per finished
job with its actual state: done, failed, cancelled, timeout) and status-bar messages. The banner sits under the project
header and posts an accessible alert event for a new error without moving focus. A Notifications dock (tabbed with
Jobs) lists the history with details and shows the actual job counts (no percentage or time estimate). Modal dialogs
remain only for blocking decisions (recovery choice, unsaved close, consent, destructive confirmation). The classic
window is unchanged.

## Limits

Automated evidence only: the modal count is measured by an application event filter during a scripted routine
sequence. Screen-reader output was not observed; the alert event is sent, its presentation depends on the reader.
