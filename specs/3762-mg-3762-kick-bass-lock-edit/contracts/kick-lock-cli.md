# Contract: midigenesis kick-lock

`midigenesis kick-lock SONG.mid|SONG.mgproj|SONG.mgchart --bass NAME --drums NAME [--window TICKS]
[--kick-pitches A,B,...] [--dialect funk|industrial] [--json] --out OUT.mid|OUT.mgproj|OUT.mgchart`

Text report: `kick_lock bass=<name> drums=<name> window=<ticks> bass_notes=<n> on_kick=<a>/<n> -> <b>/<n> moved=<m>`.
JSON (`--json`): `{"schema":"mg.kick_lock/1","bass":..,"drums":..,"window":..,"bass_notes":..,"on_kick_before":..,
"on_kick_after":..,"moved":[{"index":..,"from":..,"to":..}]}`.
Exit: 0 written; 2 usage (missing option, output = input, unknown extension, .mgchart without --dialect); 3 I/O;
4 unreadable song; 5 refused (track missing, no kick notes, window out of range, importer refusal).
