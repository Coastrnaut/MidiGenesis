# Data model: MG-4150

| Answer field | When | Value |
|--------------|------|-------|
| read | every answer after the tools are built (dry, finished, stopped by the loop) | {"branch": NAME, "revision": "rev_..."} |
| draft_note | proposing role, branch other than main | "proposing is not possible on a draft: proposals are made against main's head, so this run on 'NAME' can stage none" |
| main_head, main_unchanged | as before | unchanged |

Event line (`--events`, standard error): adds `read_from` {"branch", "revision"} when the tool's result names it.
