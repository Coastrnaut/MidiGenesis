# Contract: `studio album findings` and the arc rank (MG-1419)

`studio album findings --project DIR [--album TOKEN] [--json]` (studio family mg.studio.cli/1). Read-only, offline,
deterministic, advisory. Exit codes as the other album commands (0 ok; 7 no album).

result:
- outcome: `listed` (findings computed; the list may be empty)
- album, order (track ids)
- findings: mg.album.findings/1 object: schema, findings[], counts{palette, reprise, near_duplicate}, not_measured[],
  motifs[{name, status}]
- note: "advisory findings of the album checks; nothing is changed; reprises are left to the author"

Each finding: kind, track, position, seam ({from, to, join} or null), seam_note (when null), statement and the subject
fields of data-model.md.

`studio album arc --rank` (scored, orders > 0) adds to `arc`: rank (integer >= 1), ties (integer >= 0) and, when ties > 0,
tie_statement "tie: N other order(s) reach the album order's score S". Without --rank the output is byte-identical to MG-702's.
