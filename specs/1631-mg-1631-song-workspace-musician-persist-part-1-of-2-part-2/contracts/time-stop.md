# Contract: compose time limit

## Library
`FullSongOptions::budget.maxWallMs` (0 = no limit) counted from the start of `runFullSongWorkflow`. Each window checks it
before it starts; refused windows write nothing. `FullSongReport::timeStop` is set when the limit was reached and at
least one window was refused for it; the review stage then does not run (`critiqueStop` = `skipped_time_stop`).

## `midigenesis_ws compose DIR --time-limit SECONDS`
- SECONDS: whole number 1..604800, else usage error (exit 2), nothing written.
- After a time stop, text output:
  ```text
  time limit: the time limit of N seconds was reached; the compose stopped before the next part
  complete sections: 1, 2 (last complete: 2)        | "complete sections: none"
  remaining parts (K):
    section 3, Bass, bars 33-40 (rhythm)
    ...
  ```
  followed by the usual draft branch lines; exit code 9 (budget).
- JSON: `report.time_stop` as in data-model.md, plus top-level `"time_stop": true`.
- Main is never changed.
