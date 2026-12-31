# Converge draft (writer): MG-2634 (group-6 build agent): PART

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): PART. Nothing built or run yet (no builds before the end of gate 2); task boxes stay open until the agent's own logs
exist. Tests carry no `history`/`full` label. Plants (patches outside the repository, C:/GIT/MidiGenesis-tmp/spec-handover/):
planted-2634-{scope-ignored,low-above-rate}.patch; each check also rejects its own planted report in process.
Built: AC-2 (bars scope), AC-4 (ledger name), AC-5 (intervals). Not built, open for a later pass: AC-1 detector comparison
(T009-T013), AC-3 surface wording check (T020-T022), the MCP fields of score.screen (T017), the byte-literal baseline of T001,
and SC-006's other four planted faults. Design note: the track part of the scope reuses MG-2304's `--tracks` (already on main)
instead of a new ScreenScope type; `scope` is added only with `--bars`, so `--tracks` alone keeps its MG-2304 output.
Ledger note for the next bundle (alloc-after-q.md line 576): the overlap score is refused as a search target (RP-744,
src/evolution/diversity_search.cpp:278) - not changed here.

Caller chain: `midigenesis_ws studio screen --references R.json --score SONG [--tracks NAMES] [--bars F-L] [--uncertainty]`
-> row addScreenCommand (src/cli/studio/studio_screen.cpp) -> cmdScreen (--bars parsed into ScreenOptions firstBar/lastBar,
studio.usage.bars) -> analysis::originalityScreenJson with options (src/analysis/originality_screen.cpp, block "MG-2634" at its
top: screen.scope refusals, notes outside the bars removed, `scope` added) -> screenReport -> errorRatesJson(mode, threshold,
uncertainty) (src/analysis/originality_error_rates.cpp, wilsonIntervalJson).

| Item | Code | Registered test |
|---|---|---|
| FR-001, SC-001 detector comparison | not built | none (LEFT) |
| FR-002, SC-002 scope and refusals | originality_screen.cpp MG-2634 block; studio_screen.cpp --bars | backlog.r8_361.ac02_selected_scope (tests/originality_screen.cmake) |
| FR-003, SC-003 surface wording | not built | none (LEFT) |
| FR-004, SC-004 weighting under the ledger name | unchanged MG-1242 | backlog.r8_361.ac04 (tests/screen_modes_core.cmake) |
| FR-005, SC-005 Wilson intervals | originality_error_rates.cpp wilsonIntervalJson | backlog.r8_361.ac05_error_uncertainty |
| FR-006 unchanged without the requests | scope and intervals only on request | ac02 (no scope key), ac05 (block equals the plain one without the interval fields) |
| SC-006 six planted faults | 2 of 6 (scope, interval) | inside ac02 and ac05 |

```
PATH   command: midigenesis_ws studio screen --references refs.json --score song.mgproj --tracks lead --bars 9-12 --json
INPUT  a 32-bar song with lead and bass; the reference phrase only in lead bars 9-12
SEES   exit 0; outcome hit; scope {tracks [lead], bars [9, 12]}; "bars 1-8" and "bass" clear; --bars 12-9 exit 2 studio.usage.bars;
       --bars 40-50 exit 5 naming [screen.scope]
STORED nothing (read-only)
KILL   not applicable
NOT    without --bars no scope key; without --uncertainty no interval fields
TEST   backlog.r8_361.ac02_selected_scope and ac05_error_uncertainty (gate tier), run `studio screen` in process through studio::run
```

## Correction (2026-12-30)

From C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md (sha256 fd8a6bc80f), findings at MG-2634, read at cd0451833d. Checked at
89f9d3d959: `--bars 40-50` ends with exit 5, `studio.validation.source` naming `[screen.scope]`
(tests/core_standalone/screen_part2_check.cpp:162-164; kExitValidation is 5, src/cli/param_parse.h:22), as
contracts say. The walk above said exit 3 and is corrected; T016 in tasks.md says 3 as well and is wrong in the same way.
The rows FR-001 and FR-003 above ("not built") are out of date: both are built and tested by
backlog.r8_361.ac01_conflict_observable and ac03_surface_terminology (tests/originality_screen.cmake:22).
The US1 Independent Test and T013 expect the wrong detectors to match a re-rhythmed copy. The built check is right; they read
(same report, MG-2634 T013): "a reference phrase copied with a changed rhythm matches in the contour representation, but not
in the top-line near-literal screen or the guard's note run; the interval steps and the invariant fingerprint keep the rhythm
and don't match either."
