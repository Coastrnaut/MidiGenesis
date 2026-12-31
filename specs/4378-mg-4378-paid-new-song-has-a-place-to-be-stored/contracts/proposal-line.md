# Contract: a proposal in a song that holds AI notes

1. An AI step of the person in the studio stores each answer as line and first version in one step. The line carries the step's mark.
2. On that line the AI-notes rule gives way once: change by an agent, the mark is the step's own, the line holds nothing yet but the version it started from.
3. All other cases return `ws.service.ai_notes_protected` and store nothing: no line, no version.
4. A mark by an agent, a script, a command or a file import: `ws.service.not_permitted`, nothing stored.

5. **Apply MGL plan** by the person in the studio: stored as the person's version; the writer's name stays; the notes are protected as before. The same plan by a command, a script or an agent: case 3.

**`studio song create`** in a song (or on a `--branch`) that holds AI notes:

| Call | Outcome |
|---|---|
| provider given, plan step not reached, `--until` plan or later (also a dry run) | exit 7, `ws.service.ai_notes_protected`, `calls` 0, no attempt booked, no line made |
| generate not reached, `--until` generate or approve | the same |
| no provider, `--until` brief, plan or review | as today |
| plan step reached, `--until review --resume [--plan-out FILE]` | as today, and the file is written |

**Message** (the parts in brackets only when they apply): `this song holds notes that an AI wrote, and this command would write over them; nothing was sent, booked or changed. Start a
new song folder, name a line without AI notes with --branch, or use the AI song flow in the studio, where each change waits for your approval. [The plan of this flow is kept on DRAFT: write
it to a file with --until review --plan-out FILE --resume; nothing is sent.]`

**Exit code**: `ws.service.ai_notes_protected` ends every studio command with 7.
