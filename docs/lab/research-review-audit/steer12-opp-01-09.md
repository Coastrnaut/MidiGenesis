# Steering round 2 review: OPP-01 to OPP-09

Research review of ChatGPT's independent review, steer.md section 12.2.3, ranks 1 to 9. Doc-only.

- Steer copy: round8/integ ee41ad5c1. Pinned source: round8/integ 463505914. Backlog: 2df1d91f6.
- Every file:line below is at 463505914 unless marked otherwise. "Plan" means
  `docs/lab/engineering/rounds/round8/round8-plan.md`. "Master plan" means `round8-master-plan.md` beside it.
  "Backlog" means `docs/lab/engineering/backlog.md` at 2df1d91f6.
- Owner context used: RC1 is exploratory. Musician-first value for people taking songs into a DAW. No manual Ableton
  step; DAW work is automated with REAPER scripts. No participant study. Metrics are guards, not quality judgements.
- Verdicts: **accurate**, **partly accurate**, **wrong**. Sizes: S < 3 h, M 3-12 h, L > 12 h.
- No build, test, binary or protected path was used. Code was read with `git show`.

## OPP-01 Fail-closed paid dry-run and exact preflight

### 1. Evidence check

| ChatGPT claim | Verdict | Our check |
|---|---|---|
| post-experiments-sweep:13: fullsong ignores the flag | accurate | `docs/lab/engineering/rounds/post-experiments-sweep.md:13`. Code agrees: `cmdFullSong` (tests/tools/real_validation.cpp:1967-2010) never reads `dry-run`. Bench parses it strictly (:2216-2218) and aisong too (:2787). |
| Covered by MG-1078..1081, 1101, 1109 | accurate | MG-1078 scope says "fixes cmdFullSong ignoring dry-run, real_validation :1967", "unknown keys refused", transport spy (plan, MG-1078). Its AC is R8F39-AC01, "Synthetic fullsong with transport spy ... Zero transport attempts" (backlog:1476). |
| Enumerate every entry (fullsong, album, bench, production, CLI, MCP) | accurate, and needed | R8F39-AC01 names fullsong only. `dry-run` handling also lives in 15+ files under src/cli, src/mcp/studio and src/orchestration. A single-command fix would leave the others untested. |

Already covered: MG-1078 (fix and spy), MG-1079 (cap, reserve, no resend, truncation), MG-1080 (payload),
MG-1081 (paid program out of the test binary), MG-1101 (final tool-less turn). OPP-01 adds only the "every entry"
breadth.

### 2. User value

**Low** for a musician. `real_validation` is a test harness under tests/tools, not a product path. The value is
spend safety for the owner. It is a hard precondition for the 400 USD study.

### 3. Risks ChatGPT missed

- **A dangling flag is dropped without notice.** `mgrv::run` reads pairs with `i + 1 < args.size()`
  (real_validation.cpp:4927-4930). A command ending in a bare `--dry-run` loses the flag and runs for real.
- **Unknown flags are accepted.** `Args` is a plain map (real_validation.cpp:818-834). A typo such as `--dryrun yes`
  or `--dry_run yes` is ignored, and the run is live.
- **Production parses loosely.** `cmdProduction` uses `a.get("dry-run") == "yes"` (:4295), not `strictYesNo`
  (:930-937). `--dry-run true` or `--dry-run YES` is silently live. Only bench and aisong are strict.
- `resume`, `resolve` and `connect` (:4942-4946) have no dry-run at all. A probe that is meant to be safe must not go
  through them. The sweep's lesson "never use fullsong --dry-run as a no-send probe" (CLAUDE.md freeze section) shows
  that operators already treat the flag as a probe.

### 4. Better or cheaper variant

Two steps.
1. **S hotfix after the paid window, before any new paid call:** refuse an odd argument count and any unknown key in
   `mgrv::run`; use `strictYesNo` everywhere; make `cmdFullSong` stop after a printed worst-case preflight; add a
   transport-spy test per command. This alone closes all four routes above.
2. Leave the authorization record, caps and the breadth census of the studio CLI/MCP no-send paths in MG-1078..1081
   as planned. Add "every real_validation command and every studio no-send path" to R8F39-AC01 as an amendment
   note, not a new item.

Never on the frozen RC1 build.

### 5. Rank and size

**Rank 1.** Variant S; full OPP M (already MG-1078 scope).

## OPP-02 Scoped regeneration with explicit strategy, protected notes and transactional failure

### 1. Evidence check

| ChatGPT claim | Verdict | Our check |
|---|---|---|
| edit.cpp:127-175 validates tracks | accurate | edit.cpp:129-135. |
| "silently chooses default for unknown stored engine" | partly accurate | edit.cpp:144 falls back to a role default. The strategy name is logged (edit.cpp:173), so the core is not fully silent. But the GUI drops the report (mainwindow.cpp:1681-1682 returns only `okStatus()`), so the user never sees it. |
| "mutates tracks sequentially" | accurate for the function | edit.cpp:142-174 writes `t.notes` per track; a failure at :158 on track 2 leaves track 1 changed and the id counter advanced (:167). |
| Partial mutation reaching the user | not claimed, and correctly so | Both callers work on a copy: `StudioDocument::apply` copies, then commits only on success (document.cpp:342-346); `nativeVariantGenerator` copies the base (variant_jobs.cpp:332, :347). ChatGPT itself warns against calling this a UI defect. |
| keeps locked and prior-start notes, clips new durations | accurate | edit.cpp:160-166. |
| no retained/new overlap check | accurate | nothing between :164 and :171 compares fresh notes with kept ones. |
| Fold MG-1057, 1059-1062 | accurate | MG-1059 "fixes the edit.cpp:144 hidden replacement", locks, crossing notes, stale revision. MG-1060 reject/undo. Master plan:74, :154 and :460 already state the copy-on-success finding and the collision risk. |

### 2. User value

**High.** Keeping a good chorus and redoing only the bass is the core reason to edit generated MIDI before the DAW.
The feature already exists (GUI "regenerate selection", variant jobs). The work is correctness, not a new capability.

### 3. Risks ChatGPT missed

- **One explicit strategy for every selected track.** edit.cpp:144 applies `spec.strategy` to all tracks whatever
  their role. A bass strategy can run on a drum track (whose range is then forced to 27-87 at :156).
- **The GUI seed is wall-clock time and is not recorded.** mainwindow.cpp:840 passes
  `QDateTime::currentMSecsSinceEpoch()`; the revision label (:1680) holds only the bars. The result cannot be
  reproduced or explained.
- **The GUI widens the scope.** mainwindow.cpp:1677 rounds the end up to a whole bar. A selection ending mid-bar
  regenerates the rest of that bar. The scope shown must be the scope applied.
- **Export can shorten a locked note.** A fresh note overlapping a kept locked note of the same pitch is later
  resolved by the SMF overlap rule, which shortens the earlier note with no lock check (smf.cpp:287-311). The rewrite
  is reported, but the locked note is still changed in the file the DAW receives.

### 4. Better or cheaper variant

Treat it as audit-and-fix, not three M slices. The transaction already exists at both callers. Keep MG-1059/1060 and
add four acceptance cases: per-track strategy, recorded seed in the revision label, applied scope equals shown scope,
and no export rewrite of a locked note. That fits MG-1059/1060 without a new item.

### 5. Rank and size

**Rank 2.** M (remaining gap), not L.

## OPP-03 Phase-aware backlog readiness and acceptance repair

### 1. Evidence check

| ChatGPT claim | Verdict | Our check |
|---|---|---|
| 17 later-ID conditions | accurate | 17 "Later-id ordering" entries in the plan (18 matches less the header rule at plan line 11). |
| MG-1043/MG-1078 cycle under whole-feature edges | accurate | MG-1043 lists MG-1078 as a later-id soft predecessor; MG-1078's dependency line names MG-1043. |
| MG-1012 AC missing | accurate | MG-1012: "master plan AC to be added in the amendment window". |
| Fold MG-1001/1002/1004 | partly accurate | None of these schedules work; they are ledger roundtrip, integration review and check dispositions. No existing item is a readiness tool. |

The plan already separates the phases in words: "Draft predecessors" against the dependency line, and MG-1078 says
"MG-1043 (staged interface)". CLAUDE.md schedule rule 2 (pipelined Spec Kit) already allows specify..tasks before a
predecessor is done and holds implement. So the phase model exists as a process rule.

### 2. User value

**Low.** Internal planning only.

### 3. Risks ChatGPT missed

- Round 8 merges into main only after the evidence lane. A new governance tool built now lands late and serves a plan
  that is mostly scheduled by then.
- A second readiness record, even typed, invites drift from the ledger and the PM's ready queue
  (`.claude/worktrees/pm/ready-queue.md`).

### 4. Better or cheaper variant

S, no tool. (a) In the next amendment window, split MG-1043's acceptance into mock and live parts, so the live guard
waits for MG-1078 and the mock part does not. (b) Write MG-1012's AC. (c) The PM's ready queue lists the 17
later-id conditions with their phase (draft, implement, accept). Build a checker only if a slot actually deadlocks.

### 5. Rank and size

**Rank 9.** Variant S; ChatGPT's tool M.

## OPP-04 Ableton-ready producer pack

### 1. Evidence check

| ChatGPT claim | Verdict | Our check |
|---|---|---|
| smf.cpp:155 same-tick program ordering | accurate | smf.cpp:155-157. |
| smf.cpp:285-315 overlap policy and report | accurate | smf.cpp:285-312 (rule), :315 onward (describe). |
| smf.cpp:346+ versioned conversion | accurate | `compositionToSmf(..., SmfExportVersion, ...)` at :346. |
| production_midi.cpp:139-215 control lanes, reserved controllers, track names | accurate | reserved controller refusal :138-139, lane parse :179-215, name lookup :203-208. |
| studio_album_export.cpp:1-6 | accurate | header documents shared export and manifest (:1-6). |
| Fold MG-1037..1041, 1088..1091 | accurate | G9 (SMF contract, section clips, staging) and G20 (DAW report, placement, scripted edit, support claims). Master plan §3.5 already holds the full design. |
| "Actual Live roundtrip in OPP-14" | conflicts with the owner | OPP-14 was dropped by the owner ("i dont want any manual steps in ableton", research 12.3 input, 9590557a3). |

### 2. User value

**High.** A clean, aligned, named multitrack pack is the handoff the target user needs.

### 3. Risks ChatGPT missed

- **The plan still has manual DAW steps.** MG-1090 says "host export or owner step". R8F22-AC04 is "Manual/human task
  where applicable" (backlog:1371). MG-1091 has an "Ableton manual checklist". Master plan §3.5 says "Ableton Windows
  manual import/edit/export/reimport remains required for declared support". All conflict with the owner's rule.
- **The REAPER import dialog is a manual click.** reaper_import_check.lua:198 notes multi-track files "expand per the
  import dialog", and master plan §3.5 says the owner "confirms once". A fully scripted run needs that choice preset in
  an isolated REAPER configuration. We did not verify which REAPER setting or command-line option does this.
- **REAPER's project MIDI export is a dialog action.** A scripted export may need an extension or a different
  documented API path. The master plan rejects a custom SMF writer as "host export". This must be checked before
  MG-1090 is sized.
- **The existing guide is older than the current export.** Master plan §3.5: REAPER qualified on v2 (Dec 1); SMF v3 is
  not qualified.

### 4. Better or cheaper variant

REAPER-only and scripted end to end. Drop Ableton from the declared support claims; say "standard SMF; Ableton
import follows Ableton's documented SMF behaviour, not tested". Amend MG-1090/1091 and R8F22-AC04 to "scripted, no
owner step; if a step cannot be scripted, the host is not qualified". The reports, comparator and runner already exist
(cmake/owner/reaper_import.cmake, tools/repo_check/checks/daw_reports.cpp).

### 5. Rank and size

**Rank 3.** L (already split across MG-1037..1041 and MG-1088..1091).

## OPP-05 Reduce critical-path gate time while retaining assertions

### 1. Evidence check

| ChatGPT claim | Verdict | Our check |
|---|---|---|
| Historical 37m37s test wall | accurate (reported) | Master plan §4.3: 2,257 s at -j24, MG-963 run. |
| runner_slim.cmake:22-23, 157-159 launches old/new dev dry run | accurate | tests/r6/runner/slim/runner_slim.cmake:22-23 (`SIDE_TIMEOUT` 1500 s), :157-159 (`${PYTHON} -I ... --dry-run`). |
| tests/fluidsynth/CMakeLists.txt:36-39 serial loader | accurate | `RUN_SERIAL TRUE TIMEOUT 600` at :38-39. |
| Fold MG-1005..1014, 1033..1036, 1094 | accurate | Census, timing, tiers, isolation, fixtures, selection. Master plan §4.2-4.3 already sets the 2x feedback and 25% gate targets and the per-test audit. |

### 2. User value

**Low** directly. High for engineering throughput.

### 3. Risks ChatGPT missed

- Most of the slow time is old-against-new Python parity: r7 equivalence (~3,710 test-seconds), runner_slim (447 s,
  its old side is Python at :157) and E15 parity (991 s). These end when MG-1084 retires the old Python. Speed work
  before that may optimise tests that are about to leave.
- Timing samples need a quiet machine; until the MIDI lane ends, samples taken on the shared host are not comparable.

### 4. Better or cheaper variant

Order the work by retirement: move each old-against-new parity test to the extended tier the moment its retirement
proof is recorded (master plan §4.3 "Tier A"). Do this before census tooling for everything else. Most of the wall
time goes with little new code.

### 5. Rank and size

**Rank 6.** L (already planned).

## OPP-06 Optional offline FluidSynth preview pack

### 1. Evidence check

| ChatGPT claim | Verdict | Our check |
|---|---|---|
| fluidsynth.h:2-5 forbids link, bundle and download | accurate | include/midigenesis/export/fluidsynth.h:2-5. |
| fluidsynth.cpp:23-57 binds synth/bank/program/note/CC/bend/render | partly accurate | symbol list :20-27, binding :37-53, check :55-60. No all-notes-off or sustain symbol; those go through `fluid_synth_cc`. |
| fluidsynth.cpp:74-83 bounds and checks SoundFont | accurate | :74-90 (size bound :83, RIFF sfbk :89). |
| instrument_source.cpp:26-41 approved entries; :47-78 banners | accurate | :26-38 (hash, licence, approver required), :44-80. |
| tests/fluidsynth mock libraries | accurate | tests/fluidsynth/CMakeLists.txt:12-17 ("not FluidSynth; never real evidence"). |
| src/qt/CMakeLists.txt:29 dlopen seam | accurate | :29-31. |
| New owner-amended scope after RC1 | accurate | No Round 8 item covers a pack. The plan only reuses FluidSynth in audition (master plan §3.2 table). |

### 2. User value

**Medium-low** for the target user. Someone taking songs into a DAW will hear them with their own instruments there.
Better in-app sound helps choosing between alternatives, not the handoff.

### 3. Risks ChatGPT missed

- **Licence text in the repo.** The owner's term scan already blocked a branch for carrying licence texts
  (post-experiments-sweep.md:28, the C55 merge). LGPL-2.1 notices would meet the same scan. Any pack needs an owner
  decision on where notices live before any engineering.
- **The cheaper preview already exists outside the app.** reaper_import_check.lua:206-221 renders a MIDI file to WAV
  through ReaSynth. For DAW-bound users, REAPER is already the reference sound path.
- The fixed approval manifest (instrument_source.cpp:30) means any shipped bank needs an approver entry per hash. Each
  bank update is an owner action.

### 4. Better or cheaper variant

Option C with a short setup check: detect a user-installed FluidSynth and a user-chosen SoundFont, show the existing
banner (instrument_source.cpp:62, :78), and document the steps. S-M. Keep the rights and packaging review (option A) as
research-only feasibility, with no repo licence texts, until the owner decides.

### 5. Rank and size

**Rank 7.** Variant S-M; ChatGPT's pack L.

## OPP-07 One excellent offline first-song recipe and a short editable hook

### 1. Evidence check

| ChatGPT claim | Verdict | Our check |
|---|---|---|
| "R: master plan §3.2 pop slice" | partly accurate | The pop slice is master plan §3.3 (OD-R8-11, POP-01..06). §3.2 is the reuse table. |
| Fold MG-1056, 1066, 1068, 1074, 1096 | accurate | hook checks, 8-bar source to song, recipes, first-song path, first offline song and latency. |
| 60 s time-to-first-preview, measured not promised | accurate | master plan §3.1 and POP-02 say the same. |

OPP-07 adds nothing that §3.3 does not already plan.

### 2. User value

**High.** The first song is the first impression, and an editable 8-bar hook is the natural unit to drag into a DAW.

### 3. Risks ChatGPT missed

- POP-06 asks the owner to "assign instruments in REAPER and edit one note" and records "time, help, kept material,
  frustration" (master plan §3.3). That is a manual REAPER step and close to a participant-style measure. It should be
  scripted where possible and limited to the owner's own decision.
- POP-05 ends with "actual host export/edit/reimport", which inherits the manual export step in OPP-04.

### 4. Better or cheaper variant

No new item. Amend POP-05/POP-06 to use the scripted REAPER route and record only the owner's keep/change decision.

### 5. Rank and size

**Rank 4.** M (already planned).

## OPP-08 Falsify metrics with independent planted contrasts before optimization

### 1. Evidence check

| ChatGPT claim | Verdict | Our check |
|---|---|---|
| manuscript:7-24 findings | accurate | docs/lab/paper/manuscript.md:9-23: parser fallback, integer truncation, same-pitch overlaps, two misassigned metrics, 183 of 229, 58 second repairs, 8 notes lost. |
| Existing MG-1047..1050, 1058, 1102..1107 | accurate | MG-1102 (lock/edit-cost oracle, goldens G01-G21), MG-1103 (controls N1-N4, P1-P3), MG-1104 (planted gaming case), MG-1105 (undefined instead of renormalised), MG-1106 (independent port of 14 composite members), MG-1107 (one melody line). |

### 2. User value

**Low.** Metrics are guards, not quality judgements. Research value is medium.

### 3. Risks ChatGPT missed

- The planned items cover the composites, locks and edit cost. They do not cover the other metrics. Planting
  contrasts for all ~124 metrics would be large work for guards nobody optimises.
- Expected directions must come from research before the run (MG-1103 already says so). A contrast list written by
  engineering would test the metric against itself.

### 4. Better or cheaper variant

Limit to the metrics that the product shows or that the 400 USD study reports. Research writes one planted pair per
metric with its expected direction or "undefined". Add it as MG-1103 cases, not a new item.

### 5. Rank and size

**Rank 8.** S-M residual (the rest is MG-1102..1107).

## OPP-09 Aligned alternatives with factual note diffs and selective promotion

### 1. Evidence check

| ChatGPT claim | Verdict | Our check |
|---|---|---|
| variant_jobs.cpp:268-276 validates request/token/time budgets | partly accurate | Profile checks are :269-273; request, token and time limits are :274-278. |
| Fold MG-1072/1073/1075 | accurate | distinctness and reject-all (MG-1072), duplicate marking, factual difference, stop and all-notes-off (MG-1073), develop-idea path (MG-1075). |
| "selective promotion" as new value | partly accurate | Selective acceptance by bars and tracks already exists: src/orchestration/selective_acceptance.cpp:1-20 (MG-508) calls `DocumentBridge::acceptPartial` (document_bridge.cpp:213). ChatGPT does not mention it. |

### 2. User value

**Medium-high.** Hearing two or three bass lines on the same origin and keeping one is a strong musician workflow.

### 3. Risks ChatGPT missed

- Existing selective acceptance (MG-508) must be audited first, or Round 8 may build a second one.
- Variants made by the native path inherit OPP-02's fresh/locked collision (variant_jobs.cpp:347 calls the same
  `regenerateRegion`). Alternatives are only as safe as MG-1059.

### 4. Better or cheaper variant

Audit-and-extend MG-508 inside MG-1072/1073: same origin and render settings, factual diff, reject-all. No new item.

### 5. Rank and size

**Rank 5.** M (already planned).

## Summary

| OPP | ChatGPT rank/size | Evidence verdict | Existing cover | User value | Our rank | Our size |
|---|---|---|---|---|---|---|
| OPP-01 dry-run fail-closed | 1, M | accurate | MG-1078..1081, 1101; R8F39-AC01 | low (spend safety high) | 1 | S hotfix, then M in MG-1078 |
| OPP-02 scoped regeneration | 2, L | mostly accurate; "silently" partly | MG-1057, 1059..1062 | high | 2 | M |
| OPP-03 phase-aware readiness | 3, M | accurate; fold targets partly | none as a tool; process rule exists | low | 9 | S (no tool) |
| OPP-04 producer pack | 4, L | accurate; OPP-14 link conflicts with owner | MG-1037..1041, 1088..1091 | high | 3 | L |
| OPP-05 gate time | 5, L | accurate | MG-1005..1014, 1033..1036, 1094 | low | 6 | L |
| OPP-06 FluidSynth pack | 6, L | accurate; one range partly | none | medium-low | 7 | S-M variant; L pack |
| OPP-07 first-song recipe | 7, M | partly (wrong section, §3.3 not §3.2) | MG-1056, 1066, 1068, 1074, 1096 | high | 4 | M |
| OPP-08 metric falsification | 8, M | accurate | MG-1102..1107 | low | 8 | S-M residual |
| OPP-09 aligned alternatives | 9, M | partly (line range; misses MG-508) | MG-1072, 1073, 1075; MG-508 shipped | medium-high | 5 | M |

**Wrong or partly accurate ChatGPT claims**

1. OPP-02: "silently chooses default". The core logs the strategy (edit.cpp:173); the GUI drops the log
   (mainwindow.cpp:1681-1682).
2. OPP-04: "Actual Live roundtrip in OPP-14". The owner dropped OPP-14 and refuses manual Ableton steps.
3. OPP-07: cites master plan §3.2 for the pop slice; it is §3.3.
4. OPP-09: presents selective promotion as new; MG-508 selective acceptance already exists.
5. OPP-09 and OPP-06: line ranges are slightly off (variant_jobs.cpp :269-278; fluidsynth.cpp :20-60).
6. OPP-03: MG-1001/1002/1004 are not readiness work, so "fold" has no real target.

**New risks for the PM**

- real_validation drops a dangling `--dry-run`, accepts unknown flags, and `production` parses the flag loosely
  (real_validation.cpp:818-834, :4927-4930, :4295).
- The SMF overlap rule can shorten a locked note in the export (smf.cpp:287-311).
- GUI regeneration uses a wall-clock seed that is not recorded and widens the scope to whole bars
  (mainwindow.cpp:840, :1677).
- MG-1090, MG-1091, R8F22-AC04 and master plan §3.5 still contain manual DAW steps, against the owner's rule.
- An LGPL pack would bring licence texts that the owner's term scan has blocked before.

Eight of the nine OPPs are already in Round 8. The real additions are small: the OPP-01 hotfix, four extra OPP-02
acceptance cases, and the scripted-only amendment for OPP-04 and OPP-07.
