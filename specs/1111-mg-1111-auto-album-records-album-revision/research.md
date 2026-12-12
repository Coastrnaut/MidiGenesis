# Research: MG-1111

## R1 Where the album is written
- Decision: in mg_core `AutonomousAlbum::run`, inside `finish` before the `album_stop` record, through a local
  `ws::AlbumService` on the run's WorkspaceService.
- Rationale: one place covers every outcome; the stop record then carries the album; the CLI and any other caller
  (MCP, future studio) get the same behaviour.
- Alternatives: write in the CLI after the run (the stop record would not name the album; other callers would differ).

## R2 Base revision and existing albums
- Decision: base = head token if an album exists, else ""; a store refusal (ws.album.*) fails the command with that
  code. Append-only history keeps earlier revisions.
- Alternatives: refuse when an album exists (E32 reruns break); skip when one exists (defect stays).

## R3 Track branch identity
- Decision: `Track.branch` = `BranchRecord.id.str()` of the branch named in `track_branches` (looked up through
  `WorkspaceService::branches()`), as mg.album/1 requires "brn_..." ids.

## R4 E32 album step
- Decision: `studio album check --project P` (read only) after a successful `auto album`, unit `<unit>|album`, step
  `album`; duplicates still runs after a successful auto album regardless of the album step result. The replay consumes
  the album call only when it is the next recorded call, so old step lists replay byte-identically. The E32 equivalence
  test compares argv sequences with the new step list's `album check` calls removed (the oracle predates the step).
- Alternatives: a new `album show` command (out of scope); requiring the step in the replay (breaks recordings made
  before this feature).

## R5 Determinism
- The album token is "a<n>-<albumHash>"; albumHash is over canonical album bytes including branch ids. The core test
  uses a deterministic id generator so rerun equality of toJson holds; the CLI test compares number and the name-to-id
  mapping.
