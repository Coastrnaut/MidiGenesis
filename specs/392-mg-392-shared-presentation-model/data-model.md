# Data model: MG-392

| Entity | Fields | Rules |
|---|---|---|
| SongView | revision (string), serial (u64), song (non-owning pointer), readOnly | serial advances only on a changed publish; song never null after the first publish |
| ViewReport | id, workspace, name, revision, serial (last read) | behind when serial != current serial |
| View state | workspace (default Compose), level (default Simple), viewSerial | change notifies once; never touches SongView |
| CommandSpec | id (non-empty, unique), label, needsSong, mutatesSong | registered once |
| CommandRecord | id, source, revision at dispatch, code ("" = ok) | bounded log, 256 newest |

Nothing is persisted. Owner of music: StudioDocument / song workspace.
