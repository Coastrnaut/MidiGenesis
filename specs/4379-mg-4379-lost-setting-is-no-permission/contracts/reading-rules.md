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

## Merge with MG-4318 (settings pages keep newer values)

Three files conflict (tried with `git merge-tree` on dda768a3fd and 282f16b38b); one more place merges by itself and is then wrong:

1. `ai_connection_wiring.cpp`: keep both include lines.
2. `panels.cpp`, `setNetworkMode`: take MG-4318's `editNetwork` and add `n.modeLost = false;` in it. `readStored` keeps MG-4318's body and
   opens with `qt::openUserSettings(settingsFile_)`.
3. `provider_studio.cpp`: keep MG-4318's three `connect` lines and the one of the button; keep both groups of lines in `refresh`;
   `setInspectPayload` becomes `edit([on](auto& p) { p.inspectPayload = on; p.unconfirmed.removeAll(qt::kLostPayload); });`.
4. **Merges without a conflict, but must be changed**: in `setBudget`, MG-4318's `edit` copies only the values. Each of its three lines must also
   take the name out of `p.unconfirmed`. `confirmLimits` calls `persist`, which MG-4318 removes; it becomes an `edit` that writes the three
   shown limits and takes the three names out.

Everything else of MG-4318 works unchanged: `edit` reads the stored settings first, so lost names are read and written back with them.
`readLostSettings` (called when the page is shown and after damage in an open window) merges by itself and stays.
`limitsPutRight`, `payloadPutRight` and `modePutRight` fail when one of these lines is forgotten.
