# MG-446 Arrangement integration (phase gate MG-432..MG-446): evidence

Worktree agent run on 2026-11-30/12-01, on top of MG-445 (d2ca8687) and the dangling-reference test fix (0d45f51d).

## First run (test-first)

`first-run.log`: the gate was written before running; its first runs failed on gate-side problems only, all fixed in
the gate or in earlier tests, none in product code:
- the fixture placed drum-role tracks off the GM percussion channel (score validation refused it) - fixture fixed;
- the provenance loop iterated `svc->history(...).value()` of a temporary `Result` (dangling range-for) and printed
  nothing; the same pattern was found in the MG-444 and MG-445 read-only checks and fixed there in commit 0d45f51d
  together with branch-count assertions so the "heads unchanged" comparisons cannot pass vacuously;
- the initial empty version of a workspace is authored by `system`; the provenance check now allows exactly that
  version (sequence 1) and requires `user` for every other main version.

## Build and tests

- `build-release.log`: full Release build, /W4 /WX, exit 0.
- `ctest-release-targeted.log`: 230/230 passed (all `core.*`, timeline, arrangement MG-437..446, region locks,
  overlay, comparison, workspace/envelope/composer/workbench/MCP, project/golden/regression, `test_studio`,
  `test_edit`, `ux.*`, `docs.*`, `research.*`, `governance.*`).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset, 29/29 targeted core tests
  passed; after convergence task T008, `arrangement-integration-converge.log` (Release) and `ctest-core-debug-converge.log`
  (core) for the gate.

`core.arrangement_integration` (Qt-free, large fixture: 160 bars of 4/4 at 120 BPM, 8 sections, 20 tracks, 100,000
notes, 40 chords, in-memory workspace): plan (hard form and duration constraints committed as a constraints version,
MG-441 chorus energy target, MG-432 timeline model); rearrange (MG-437 bridge moved before the first chorus, MG-443 intro
region lock, MG-442 template alternative refused while the lock blocks it and stored after the person unlocks, an agent
candidate on a draft branch); restart (every object dropped, a new service over the same store): main, alternative and
history identical; constraints identical on main and the alternative; provenance (alternative branch by the person with
the template reason and a fork point, agent draft by `agent:melody`, every main version by the person except the empty
initial `system` version, the plan version in history); export after restart through SMF write/read/re-import: conductor
track with no notes, tempo events = tempo map, metre, key (1 + key changes) and one marker per section, end tick 307,200
= 160 bars, 320.0 s, all 100,000 notes re-imported; alternative end = template bars x 1920; MG-444 overlay lists the
candidate without a percent sign and MG-445 comparison reads main vs alternative while all three branch heads stay
unchanged; the re-locked intro refuses an agent candidate (`ws.service.locked`). Measured on this machine (not
thresholds): seed about 0.3-0.8 s, rearrange about 1.9-2.4 s, template alternative about 1.8-2.8 s, reopen about 0.2-0.3 s,
export about 0.2 s, total about 11-13 s.

`test_arrangement_integration` (offscreen, real on-disk SQLite workspace, 48-bar fixture): constraints and energy
target, outro moved as one studio gesture, template alternative through ArrangementTemplatePanel, intro region lock
through RegionLockPanel; the studio document is destroyed and a new one attaches to the same directory (writable):
token, constraints (main and alternative), region lock and reason, alternative kind/author/fork point and the moved
section are unchanged; the production MIDI export of the reopened song has a conductor first track without notes, end
tick 92,160 (48 bars) and 96.0 s, one track per composition track plus the conductor; exporting again to the same
destination is refused; exporting creates no new version.

## Other checks

`arch-check.log`, `research-check.log` (S624 new; S085 also informs).

## Spec Kit

- Analyze: 0 critical, 0 high (1 medium: key/marker counts added to the gate).
- Converge appended T008 (medium, partial: the gate did not yet use the MG-433 markers, MG-435 range selection and MG-436
  fit-song after restart); done: 8 markers with exact begin/end ticks, the intro range is exactly bars 1-20 with every
  intro note, and fit-song shows bar 1 to the end of bar 160 at 1,600 px.
- Checklists left unchecked for the lead: requirements.md 0/16, integration-gate.md 0/14.

## Limitations

- Automated gate only: no user study, listening test or DAW import test.
- The phase's panels remain undocked; the studio shell features dock them.
