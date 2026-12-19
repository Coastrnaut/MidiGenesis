# Contract: MG-3754

`midigenesis delivery-audit DIR --manifest FILE [--json]`

Text output (stdout), one finding per line, then the summary:

```
missing song-02.mid
sha_mismatch song-01.mid: expected <sha>, found <sha>
tracks_mismatch song-01.mid: expected A;B, found A;C
programs_mismatch song-01.mid: expected 33;4, found 33;-
extra notes.txt
delivery-audit: files=3 missing=1 sha_mismatch=1 extra=1 tracks_mismatch=0 programs_mismatch=0
```

`--json`: `{"counts":{...},"files":N,"findings":[{"detail":...,"file":...,"kind":...}],"schema":"mg.delivery.audit/1"}`.

Exit: 0 no finding; 5 findings; 2 usage or malformed manifest (`error: manifest line N: ...`); 3 unreadable folder or
manifest; 7 holdout path.
