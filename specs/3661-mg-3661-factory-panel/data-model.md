# Data model: Song factory panel (MG-3661)

The panel adds no file format. It reads and writes the formats of its predecessors.

| Entity | File | Owner | Panel access |
|--------|------|-------|--------------|
| Brief pool | any file (`mg.factory.pool/1`) | MG-3653 | build, import, check, save; also a Run pool |
| Cell pool | any file (`mg.factory.cells/1`) | MG-3656 | chosen as the Run pool |
| Sheet | built-in (`mg.factory.sheet/1`) | MG-3654/3667 | list, preview prompt |
| Arm | any file (`mg.factory.arm/1`) | MG-3656 | chosen; its facts shown read only |
| Plan | `run.json` (`mg.factory.run/1`) | MG-3656 | dry run as `factory plan`, show, hash |
| Approval | `consent.json` | MG-3656 | writeConsent on the person's click |
| Usage | `usage.json` | MG-3656/3662 | writeUsage, show source and age |
| Status | `status.json`, `PAUSE`, `STOP` | MG-3656 | runStatus, setFlag |
| Cell attempt | `cells/NNN/attempt-K/record.json` (`mg.factory.cell/1`) | MG-3656 | cellStates (read only) |
| Song record | `record.json` + `events.jsonl` (`mg.factory.song/1`) | MG-3659 | list, check, append listen |
| Notes | `notes.txt` (`mg.factory.notes/1`) | MG-3663 | render, write |
| Decisions | `decisions.jsonl` | MG-3672 | appendDecision, checkDecisions |
| Picks | `picks.json` (`mg.factory.picks/1`) | MG-3664 | read only |

## New Qt-free types (include/midigenesis/orchestration/factory_songs.h)

- `SongRow { std::string rel; std::string state; int events; std::vector<RecordProblem> problems; std::string title; }`
  - `rel`: folder relative to the run folder, `/` separators; `title` from the header's `title` when present.
  - Sorted by `rel` (byte order). At most three levels deep. Symlinked folders are not followed.
- `Pick { int order; int cell; std::string file; std::string sha256; }`
- `listSongs(runDir) -> std::vector<SongRow>`; `readPicks(runDir) -> Result<std::vector<Pick>>`
  (`factory.picks_missing` when no file; `factory.picks_schema` when unreadable).

## Cell row shown in the run table (from MG-3656 `CellState` and the attempt record)

| Column | Source |
|--------|--------|
| Cell | number |
| Title | pool cell title |
| Attempt | latest attempt number (0 = pending) |
| State | pending, sending (uncertain when the run is not going), replied, delivered, held, refused, failed |
| Code | outcome code (held/refused/failed) |
| Next action | runner's next action text |
| Tokens | record usage input+output when present |
| Cost | record cost when present (API); blank otherwise |

## State transitions (panel controls)

```text
no folder --Plan--> planned --Approve--> approved --Start--> running
running --Pause--> paused --Resume--> running
running|paused --Stop--> stopped
running --last cell--> done
any cell held/failed --Rerun (person, one cell)--> running (attempt K+1 of that cell only)
```
