# Data model: MG-2672

- CritiqueCitation: + `located` (bool, default true). JSON: `"located": false` only when false; `bar`/`bars` omitted
  then. Read: missing `located` = true; when false, `bar`/`bars` are ignored if present.
- AgentFinding: + `located` (bool, default true). Unlocated: no bar shown, `target.inSong = false`, target text "not
  located in the song", explanation suffix " (not located in the song)".
