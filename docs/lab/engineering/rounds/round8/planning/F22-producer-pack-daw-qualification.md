# F22 planning note: portable producer song pack and real DAW qualification

Static planning only (no MG ids yet, no Spec Kit, no build, no DAW run). Branch `round8/plan-f07-f08`, cut from
round8/integ e2e2415c6. Line numbers are at that commit.

## 1. Scope

Plan handle R8F22 (master plan §6), phase 2C (pop first), then 6A (host qualification). Entry F11, F20, existing
export and the REAPER audit (§3.2, §3.5). Reuse production_midi/export_assistant, the owner REAPER CMake launcher, the
ReaScript and the native comparator; the Lua moves through F07. Qualify SMF export version 3 and section clips with an
exact note report and a real host edit/export/reimport. Archived report replay is not fresh host evidence. Ableton
stays a manual operator task until automation is qualified. Custom drag deferred (OD-R8-12); optional safe
"Open in REAPER" only after preliminary qualification and explicit owner approval.

Acceptance references (§6.2), all manual/host where applicable:
- **R8F22-AC01** whole song: named SMF 1 with tempo changes; import, play, export/reimport; required events within the
  stated host policy; an unverified host is "not run".
- **R8F22-AC02** aligned tracks (shared with R8F12-AC01): alignment correct, workaround explicit; shifted track
  detected.
- **R8F22-AC03** tempo/meter: odd meter and tempo change; actual map behavior recorded with host version.
- **R8F22-AC04** edit: one intentional host note edit; export and compare; only the expected edit/normalization;
  unexplained loss blocks support.
- **R8F22-AC05** file handoff: standard export/open folder; optional approved Open in REAPER preserves the active
  project; no pass claimed for deferred drag.
- **R8F22-AC06** support claims: guide claims only tested support; unverified wording rejected.

Exit: whole song, aligned stems/clips with verified host placement, exact note/map/declared expression comparison
with documented normalization; real REAPER and available declared host evidence; no unsupported claim or silent loss;
standard export fallback.

## 2. Current code facts

- Launcher: cmake/owner/reaper_import.cmake (111 lines). Starts the given REAPER once with
  `-nosplash -new <lua>` (:7, :47, :58), jobs in environment, timeout capped at 300 s (:23-26), done marker, exit 4
  "SKIPPED" without REAPER (:16), log with the profile path redacted. The import dialog answer ("expand tracks, tempo
  map, markers") is a one-time owner choice (:12-14).
- ReaScript: docs/lab/engineering/owner-tools/daw/reaper_import_check.lua (258 lines). Imports with
  `InsertMedia(file, 1)` into an empty project (:198, :202), deletes all tracks between jobs (:69), opens a blank
  project with `noprompt:` and runs action 40004 Quit (:249-258; `MG_REAPER_NO_QUIT` skips it). Optional render uses
  "the most recent render settings" (action 42230, :221): it depends on global host state.
- The script already iterates every note with `MIDI_GetNote` (:85) but reports only counts, pitch range,
  first/last QN and seconds, channels (:99-106), and per-CC/program lists (:107-115). No per-note tuple list; no
  edit step; no host export.
- Comparator: `mg_repo_check daw-reaper-reports` / `daw-ableton-reports` (tools/repo_check/checks/daw_reports.cpp:1-25),
  using the independent SMF oracle (:30-31). CTest `governance.daw_reaper_reports` reads
  `.autonomy/evidence/MG-104` (tests/repo_check/batches/r6-280.cmake:24-26), which is gitignored (.gitignore:82-85)
  and not backed up: on a fresh clone the check has no data.
- Guide: docs/lab/reference/guides/daw-compatibility.md: REAPER 7.86/x64 portable, 41 files twice on 2026-12-01 with
  SMF export version 2 (:16-22); version 3 is current and not qualified (:36-37); Ableton Live 12.4.16 attempt not
  completed (:13); FL Studio, Cubase pending; Logic macOS only.
- Ableton: cmake/owner/ableton_import.cmake (298 lines) stages the MIDI Remote Script
  docs/lab/engineering/owner-tools/daw/ableton/MidiGenesisCheck (:12, :180); Live runs it only after the user selects it
  as a Control Surface (:10). Live's Object Model cannot read programs, controllers or the tempo map
  (daw_reports.cpp:20-22).
- Product pack and checklist: src/export/production_midi.cpp:475-518 writes `daw_import_checklist.md` with
  "pending human validation"; stems.json `smf_export_version` (:559).

## 3. Proposed design

### 3.1 Extend the ReaScript report (no new reporter)

- Per take: sorted tuple list `(channel, pitch, velocity, start_ppq, end_ppq, start_qn, end_qn, muted)`, repeated
  identical events kept; per-event CC/program/bend with time; markers with start/end; tempo/meter list; item
  position and length (clip placement).
- Report `schema_version` 2; old reports stay version 1 and keep their comparison.
- Edit mode (scratch only): one deterministic note edit with `MIDI_SetNote` + `MIDI_Sort` on a named job, report
  pre/post. Host export with REAPER's own Export Project MIDI only if the installed version can do it without a
  dialog; otherwise the owner does that step (checklist line) and the script reimports.
- Render: either pass explicit render settings or drop the render step from qualification (open question 2).

### 3.2 Extend the native comparator (daw_reports.cpp)

- Compare every note tuple to the oracle's spans in rational QN with a tolerance derived from division and report
  precision (6 decimals today); the result lists the exact differing notes.
- Pack mode: import all stems at one origin; check role names, common start, leading silence, tail length; clips at
  their declared absolute start versus the manifest interval; one tempo map (no duplicate conductor).
- Edit mode: expected delta computed by the comparator from the job spec (one changed note), not from the host.
- Version gate: the newest run must match the current `kSmfExportVersion` (3) before the guide may claim support.

### 3.3 Evidence and claims

- Each qualification run keeps inputs, reports, host version and hashes; the comparison summary (small JSON) is
  committed under a tracked path so the governance check has data on a clean clone (open question 3).
- Guide rows are generated from the latest comparison summaries: passed, failed or not run. Wording outside that
  table is reviewed against it (AC06).
- Ableton: a manual operator checklist (import, edit one note, export, reimport) with files and observed notes;
  automation only after the control-surface path works.

### 3.4 Optional Open in REAPER

Deferred until the owner approves after preliminary qualification. If approved: a separate script mode that opens a
new project tab, imports, never runs the clear/quit steps, never saves, and falls back to "open folder".

## 4. File ownership and shared-file write order

F22 touches: `tools/daw/reaper_import_check.lua` and `tools/daw/ableton/**` (after F07's git mv; F22 edits content
only), `cmake/owner/reaper_import.cmake`, `cmake/owner/ableton_import.cmake` (after F07's path update),
`tools/repo_check/checks/daw_reports.cpp`, `tests/repo_check/batches/r6-280.cmake` (data path only),
`src/export/production_midi.cpp:475-518` (checklist text only), the DAW guide table, and new fixtures
`tests/daw/` (job lists, tiny MIDI inputs).

Shared-file order: F07 (move scripts) -> F11 (pack, clips, stems.json v3 in production_midi.cpp and package.cpp)
-> F22 (checklist text, report/comparator) -> F23 (UI). F22 does not edit `src/export/package.cpp` or
`src/gui/mainwindow.cpp`; any UI for Open in REAPER goes to F23 after owner approval.

## 5. Predecessors

F07 (script location), F11 (pack contract, clip manifest, oracle reporting mode and QN helper), F20 (audition, for
the pop task), F06 (baseline). Host runs need the measurement host released (no runs in the paid window).

## 6. Independent oracle and test plan

- Native, no host: planted report fixtures (hand-edited JSON) against tiny MIDI inputs: one changed interior pitch,
  duration and velocity with the same count/range must fail; a shifted stem must fail; a duplicated tempo map must
  fail; an unchanged report must pass. Runs in CTest without REAPER.
- Host (owner/operator, recorded): REAPER current version: whole-song SMF 1 with tempo changes (AC01), four aligned
  stems with silent bars (AC02), 7/8 to 4/4 (AC03), one scripted note edit plus host export and reimport (AC04),
  standard export folder handoff (AC05). Missing REAPER = "not run", never pass.
- Ableton: manual checklist with files; Live's unreadable fields listed as unreadable.
- Guide review against the comparison table (AC06).

## 7. Risks

- Scratch project deletion and quit must never touch a user session: keep `-new` instance, refuse if a project path is
  supplied, keep `noprompt:` only on the scratch project.
- Render step depends on the owner's global render settings.
- Evidence is local only; a lost `.autonomy/evidence` folder loses host proof (owner backup rule applies).
- Host rounding: REAPER positions in QN at 6 decimals; derive tolerance, do not widen it after a failure.
- Licensing: REAPER evaluation licence; no purchase or install by the agent.

## 8. Proposed MG groupings

1. **Exact note report and comparator**: report schema 2 per-note tuples and per-event controls; comparator
   exact compare with planted negatives (AC01, AC03 native part).
2. **Pack and clip placement check**: stems at one origin, clip intervals, single conductor (AC02 native part).
3. **Scripted edit and host roundtrip**: MIDI_SetNote edit, host export (or owner step), reimport and delta compare
   (AC04).
4. **Qualification evidence and support claims**: tracked comparison summaries, generated guide table, Ableton manual
   checklist, version gate on export version 3 (AC06, AC05 standard handoff).
5. (Deferred, owner approval) **Safe Open in REAPER** mode.

## 9. Open questions (recommended default)

1. Host export step: automate through a REAPER action or keep it manual? Default: manual owner step unless the
   installed version exports without a dialog; record the version either way.
2. Render step in qualification: keep with explicit settings or drop? Default: drop; audio preview is F20's scope.
3. Where qualification summaries live so CTest works on a clean clone? Default: small comparison JSON under
   `tests/daw/evidence/` (tracked), raw reports stay local.
4. Ableton automation: retry the control-surface path or stay manual? Default: manual checklist for Round 8.
5. Which hosts are "declared": REAPER only, or REAPER plus Ableton? Default: REAPER qualified; Ableton listed as
   manual result or "not run".
