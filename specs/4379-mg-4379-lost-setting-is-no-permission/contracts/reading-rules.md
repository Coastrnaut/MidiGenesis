# Contract: reading rules, texts, readers

## Codes and texts

| Where | Code | Text holds |
|---|---|---|
| Claude Code (send, preview, usage reading, factory in the studio) | `net.offline` | "the stored network mode cannot be read, so it counts as Offline until you choose it again in Models > Network mode", "nothing was sent" |
| any address judged by the network rule (key check, providers, also while they run), and the reasons in the Models panel and in Compose | `net.offline` | the same sentence |
| paid request with a lost limit | `budget.limits_unconfirmed` | the limits by name, "Provider studio (Cost and budget)", "Use these limits", "nothing was sent" |
| batch offer | `budget.limits_unconfirmed` | the same sentence |
| start with a damaged file | none | the file, the copy, the four things to set again |
| no copy possible | none | the file is left as it is, changes are not kept, how to free it |
| start after damage that was met at the close | none | that the file was damaged, the copy, the same things to set again |
| AI verb with the Claude API and a lost limit | none | the sentence of a paid request with a lost limit |
| backup status while the backup settings are lost | none | "The backup settings cannot be read, so no backup is deleted." |

A refused request is not repeated and no other provider is asked. Compose goes on offline with its usual notice.

## Who reads these settings

| Program or part | Reads | Effect |
|---|---|---|
| Studio, every page and job | all, through `openUserSettings` | the rules of this feature |
| Studio start test (`--smoke…`) | all | strict, writes and copies nothing |
| `midigenesis_ws studio critique s5a` and the other local-model command | the stored mode only, read-only | refused (`studio.provider.offline`, exit 7) with a lost mode; never writes or copies |
| `midigenesis_ws` song factory, music lanes | none (own configuration and run folder) | never stopped by this feature |
| `midigenesis`, the MCP server | none | none |
| Claude Code settings file, recently opened songs, song files | separate files | not part of this feature |

## A text file counts as damaged when

- a section line has no `]` or an entry has no `=`,
- its last line has no end (an empty file has no line),
- it holds a zero byte,
- it is a folder, or cannot be opened.

## Order at a damaged file

1. Copy beside it. No copy: nothing is written, a temporary file with the marks is used; no temporary file either: settings that cannot be
   written and in which everything is lost.
2. The person is told: at the start before step 3, in an open window after it, at the next start when the window was closing.
3. The file is written anew with what can be read and the marks.

A message that was not shown stays stored as `damage/copy`. The start test does none of the three and adds neither mark nor record.

## Together with MG-4318 (settings pages keep newer values)

Merged on 2026-12-23. Every page reads the stored settings before it changes one of them, so the marks are read and written back with them.
Setting one limit, also by typing the same number again, takes only its own name out of the marks; "Use these limits" takes out all three;
the payload choice takes out its own.
