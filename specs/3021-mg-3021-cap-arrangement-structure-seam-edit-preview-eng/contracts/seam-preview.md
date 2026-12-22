# Contract: `midigenesis seam-preview` and `midigenesis.seam_preview/1` (MG-3021)

```
midigenesis seam-preview --seam N [--bars B] --out DIR FILE.mid|FILE.mgproj
```

Exit codes: 0 written; 2 usage or refused preview (bad seam, `seam.no_seam`, `seam.locked`, bad --bars); 3 I/O
(DIR exists and is not empty, a file cannot be written); 4 the song cannot be read. Offline and read-only on FILE.

Files in DIR: `untouched.mid tension.mid texture.mid combined.mid` (whole song), `audition-untouched.mid
audition-tension.mid audition-texture.mid audition-combined.mid` (notes in the audition window only),
`seam-preview.json`.

```json
{
  "schema": "midigenesis.seam_preview/1",
  "seam": 1, "from_section": "verse", "to_section": "chorus",
  "seam_tick": 7680, "window_start": 5760, "audition": {"start_tick": 3840, "end_tick": 9600},
  "arrival_root": 0,
  "takes": [
    {"take": "untouched", "file": "untouched.mid", "audition_file": "audition-untouched.mid", "sha256": "…", "audition_sha256": "…",
     "totals": {"pitch": 0, "length": 0, "velocity": 0, "onset": 0, "added": 0, "removed": 0}, "change": "no change",
     "tracks": [{"track": "Lead", "pitch": 0, "length": 0, "velocity": 0, "onset": 0, "added": 0, "removed": 0,
                 "locked": false, "approach_pitch": null}]}
  ],
  "note": "Each take plays over the same audition window with the song's instruments and levels; no listening result is claimed."
}
```

Refusal codes of the preview: `seam.no_seam` (fewer than 2 sections), `seam.range` (seam outside 1..sections-1),
`seam.window` (--bars outside 1..4, or the window would start before the song), `seam.locked`.
