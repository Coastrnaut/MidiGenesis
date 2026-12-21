# Contract: phrase lineage (MG-3048)

`studio song lineage --track N --bars FROM-TO [--revision ID]` (read-only). `N` is the track's number in the song, as `studio branch merge --track` takes it.

```json
{"schema": "mg.studio.phrase_lineage/1", "revision": "rev_...", "token": "...",
 "phrase": {"track": 3, "track_name": "Bass", "first_bar": 5, "last_bar": 8, "notes": 16},
 "steps": [{"revision": "rev_...", "sequence": 2, "author": "user", "author_type": "user", "role": "", "model": "", "operation": "manual_edit",
            "reason": "...", "created_at": "...", "parents": ["rev_..."], "notes_added": 4, "notes_removed": 4}],
 "references": {"declared": [{"reference": "...", "licence": "...", "declared_by": "...", "url": "...", "date": "..."}], "status": "declared|none_declared", "note": "..."},
 "history": {"walked": 5, "status": "closed|open", "open_at": "", "problem": ""}}
```

A version that cannot be read is an open end: the walk stops there, and no step is claimed for a version whose parent cannot be read.

Usage errors (exit 2): `studio.usage.track`, `studio.usage.bars` (not FROM-TO, or after the song's end), `ws.service.revision`.

`studio export --phrase TRACK:FROM-TO` with `--format mid|musicxml|package`: one more file `song.phrase_lineage.json` beside the song, the same record, listed in
the manifest. Other formats: `studio.usage.phrase`. A dry run lists it.

`Status ws::verifyPhraseLineage(service, record)`: `lineage.step` (missing, added or altered), `lineage.count`, `lineage.references`,
`lineage.closed`, `lineage.phrase`; the message names the version. The command and the export answer `studio.report.false` when their own record fails; the
export then writes nothing.
