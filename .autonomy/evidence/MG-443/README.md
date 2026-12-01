# MG-443 Region locks: evidence

Worktree agent run on 2026-11-30, on top of MG-442 (d8bc4b4).

## Red phase

- `red-phase-build.log`, `red-phase.log`: headers, `core.region_locks` and the panel test written first; with stub
  implementations the check failed at its first model assertion (`setRegionLocks(c, {})`).

## Build

- `build-release.log` (feature) and `build-release-converge.log` (after convergence task T012): Release with /W4 /WX,
  exit 0, no warnings.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset, 36/36 targeted core tests
  (region locks, arrangement, workspace, envelope, orchestration state, MCP) passed before convergence.

## Release tests

- `ctest-release-targeted.log`: 242/242 passed (all `core.*`, workspace/orchestration/MCP/composer/workbench/envelope
  suites, MG-437..443 panels, golden/regression/project, `test_edit`, `test_studio`, `ux.*`, `docs.*`, `research.*`,
  `governance.*`). Existing envelope/workspace fixture hashes are unchanged (region keys are written only when present).
- `ctest-release-converge.log`: the same set after T012 (242/242 passed); core preset after T012: 32/32 (`ctest-core-debug-converge.log`).

`core.region_locks` (Qt-free): model validation and limits (ids, ranges up to 2^40, tracks, kinds, reasons 1..200
without control characters, 256 locks, duplicates), canonical sorted storage, no key when empty, .mgproj round-trip;
the boundary matrix (note inside, at the first tick, ending exactly at the start, one tick longer, starting exactly at
the end, one tick before the end, added/removed/moved notes, other tracks and other kinds free, single-note lock flags
not a material change, track removal refused); controls by tick (start inside, end outside) and chords by interval;
overlapping locks both reported; removal exemption via the summary key; malformed data fails closed and its removal is
accepted; person operations from section/note/chord/range scopes with exact ticks; workspace: an agent patch inside the
region is refused naming `region:rl1 (reason: approved melody)`, a patch touching notes that end at the start, start at
the end or lie on another track is accepted, an agent removing the lock is refused (`ws.service.not_permitted`),
`saveCandidate` (workbench/composer/assistant path) is refused with no branch left behind, the MG-442 adaptation lists
`region:rl1`, the person's own edit inside the region is refused, a new service on the same store keeps the lock and
reason, a person's restore of the pre-lock version removes it and an agent restore is refused.

`test_region_lock_panel` (offscreen): naming scan clean; empty reason refused; section lock by keyboard maps to bars
5-8 exact ticks, is one undo step and leaves the music identical; lock glyph prefix (non-colour cue); note and chord
scopes; explanation names the reason; removal is one undo step; in an attached SQLite workspace the lock is a version by
`user`, the summary carries the region key, an edit inside the region is refused and one outside is accepted.

## Other checks

`arch-check.log` clean; `research-check.log` (S621 new, S620 also informs) clean; `ux-capability-check.log` 11 rows
added, 0 orphans. No dialog added (inventory unchanged).

## Spec Kit

- Analyze: 0 critical, 0 high. Converge appended T012 (high, partial: refusal messages did not carry the reason), done.
- Checklists left unchecked for the lead: requirements.md 0/16, region-locks.md 0/20.

## Limitations

- Tempo and metre changes are not region-protected.
- Legacy mode (no workspace): direct manual edits are not version-checked; agent, candidate, assistant and arrangement
  paths are.
- The panel is not docked; no user study.
