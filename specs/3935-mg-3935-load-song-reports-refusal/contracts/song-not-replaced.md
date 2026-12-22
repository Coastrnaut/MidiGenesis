# Contract: the song was not replaced

## `Status StudioDocument::loadSong(song, label, report)`

- Classic song: always ok (as before).
- Song folder: ok after the song is stored as one version, or when it equals the song shown (no version). Otherwise the code of the
  folder's answer, and nothing has changed: song, version, undo steps, import report. `songLoaded` is not emitted.
- Lock codes: `ws.service.locked`, `ws.service.lock_change_content`; the message names each lock in words.

## Texts of the main window

```text
Import MIDI: the song was not replaced: track 'Bass' is locked (bars 1-4 would change). The song is as it was. Unlock it, or start a new song folder.
Import MIDI: the song was not replaced: the song was changed elsewhere. Please try again.
Import MIDI: the song was not replaced: the song folder is open for reading only.
Import MIDI: the new song was not stored: <reason>. The song is as it was.
```

Compose adds: `The composed song is kept until you compose again or close the studio: unlock, then choose "Use the composed song".`
In the classic window it says instead: `Unlock it and compose again.`

## Returned to the caller

`importMidiFile`, `importSongText`, `openLibraryEntry`, `useComposedSong`: the `Status` of `loadSong`. `useComposedSong` without a
kept song: `compose.none_kept`.

## Notice (`shell::composedSongKeptNotice`)

Key of the job's notice, severity warning, action `useComposedSong` "Use the composed song". Resolved when the song was used.
