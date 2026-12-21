# Contract: album record (MG-3038)

`studio album record` (read-only):

```json
{"schema": "mg.studio.album_record/1", "outcome": "consistent|different|no_album", "album_id": "ws_...", "title": "...", "revision": 2,
 "places": [{"kind": "branch|version|run", "name": "...", "album_id": "ws_..."}], "problems": [], "note": "..."}
```

Added fields, only when the workspace has an album:
- `studio branch list`: a branch that is a track of the current album gets `"album": {"id", "title", "track", "track_title", "position"}`.
- `studio revision show`: the same object for a version on such a branch.
- `studio auto album-status`: `"album_id"`.

Inspector rows (studio window), for an open branch that is an album track: `album` "Album" = `<title> (<id>)`, `album_track` "Album track" = `<n>. <title>`.
Album loop panel: the id in the status line when the album is stored.

`AlbumPlacesCheck ws::checkAlbumPlaces(record, places)`: a place with another id or with none, and a track branch that is not among the places are
problems; the place is named. An album without branches and runs has no places: `consistent`, with a note that nothing shows it yet.
