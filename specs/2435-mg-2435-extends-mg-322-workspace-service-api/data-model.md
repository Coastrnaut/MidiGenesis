# Data Model: MG-2435

No new stored data. Checked existing entities:
- CheckpointRecord (workspace/store.h:83): id, branch, revision, session?, draftHash?, reason, createdAt.
- Refusal order (shell/commands.h, MG-392): shell.command.unknown < disabled < no_song < read_only < stale.
- Lock refusal ws.service.locked, stale refusal ws.service.stale, link refusal ws.store.permission.
