# Steer 12.2: research review of OPP-10 to OPP-18

2026-12-09, research agent (doc-only). Source: steer.md 12.2.3 at round8/integ ee41ad5c1. Code and plan cites are at
round8/integ 463505914 (`git show`). Round 8 items are from round8-plan.md (MG-1000..1110) and round8-master-plan.md
(called "master" below). Nothing was run. This authorizes nothing and allocates no IDs. Written under a deadline:
items marked PARTIAL had less checking than the rest.

Owner context used: RC1 is exploratory; musician-first value for songs taken into a DAW; no manual Ableton step, DAW
work automated with REAPER scripts; no participant study; metrics are guards, not quality judgements.

## OPP-10 Role-tool edit preview and compact context

1. **Evidence check.**
   - role_tool_session.cpp:8-33: partly accurate. :8-11 is the role policy check. :15-37 builds tools from a
     `SnapshotPtr`, which is `shared_ptr<const Snapshot>` (orchestration/state.h:97), so "immutable snapshot" holds.
   - :49-52 bounds staged proposals: accurate. The cap is 4 per role step (role_tool_session.h:32).
   - :103 "never touch locked material" is a prompt line in `roleToolGuidance`, not an enforcement point. ChatGPT
     does not claim it enforces anything, but the cite should not be read as a lock guard.
   - workspace/service.cpp:46-109: accurate. :46 revision token, :56-82 verified revision load, :96-111 lock marks.
   - **Already present, which ChatGPT does not note.** Staging changes nothing: the staged reply says "nothing changed
     yet" (:63). There is a GUI proposals tab with Compare, Approve, Reject, Apply revision and Remove operation
     (gui/composer_workbench.cpp:122-184). Propose-only and fuzz tool-safety tests exist (tests/CMakeLists.txt:62-63,
     MG-699, MG-698).
   - Round 8 coverage: no item is named "role-tool preview". The pieces are R8F21 (repair previews, master :758-763),
     R8F20 (no mutation before accept), MG-1080 (payload minimisation), MG-1101 (final turn without tools) and MG-1109.
2. **User value: medium.** It helps people who use Claude or Qwen inside the studio. It does nothing for the MIDI file
   that reaches the DAW.
3. **Missed risks.**
   - Most of the "no mutation before accept" contract already exists. A new feature could duplicate the workbench
     review path.
   - "Compact context" changes request bytes. That moves template hashes, which the 400 USD study's pre-send check
     depends on. Version it, and never change it under a registered study.
   - At 4 proposals per role step, the cap can hide a useful fifth change. Show the refusal to the user.
4. **Cheaper variant.** Start with an audit: trace the role-tool proposal from `takeProposals` (coordinator.cpp:841)
   to the workbench Approve button. Add only the missing pieces: a note-level diff preview, a stale-revision refusal
   test, and the same typed request on GUI, CLI and MCP. That is M, not L.
5. **Rank 6 of 9. Size M** (L as written).

## OPP-11 Paired context-aware vs context-free scoped regeneration

1. **Evidence check.**
   - The ID mapping is accurate. MG-1061 and MG-1062 are F15. R8F15-AC06 already asks for exactly this fair two-arm
     comparison (master :781). MG-1102 and MG-1103 give the lock oracle and the controls.
   - **Wrong framing: the baseline is not context-free.** `regenerateRegion` already passes key, chords and time map
     (generators/edit.cpp:138-139). It also takes the register from the track's existing notes (:147-155). The real
     contrast is "chord-aware" against "chord-aware plus neighbouring notes, motif and other-role onsets".
   - The seam metrics measure **section** boundaries (metric_seam.cpp; REV-12 5.20), not regenerated region
     boundaries. Region joins need the new MG-1061 diagnostics.
2. **User value: medium-high.** A fixed bar range that rejoins its neighbours cleanly is a direct DAW-editing benefit.
3. **Missed risks.**
   - A section-seam metric used as the outcome would measure the wrong boundary.
   - `regenerateRegion` cuts note durations at the region end (edit.cpp:166). A context arm that adds pickups or ties
     across the boundary is cut the same way. That hides the very effect being tested.
   - `seam.cadence_at_boundary` has known blind spots (REV-12 8.2). DEV briefs must not overlap the 400 USD study list
     (MG-1110).
4. **Cheaper variant.** Do not run it as a separate experiment. Run it as R8F15-AC06 through the kit once MG-1061/1062
   land, with predeclared region-join outcomes, D_lock from MG-1102 and all failures counted.
5. **Rank 3. Size M.**

## OPP-12 Future clean evidence route and registration-gap reconstruction

1. **Evidence check.**
   - "12.1 frozen runner lacks X38 corpus route; evidence-build untracked": accurate. Steer :702-703;
     rc1-corpus-entries-ruling-draft.md 1.1-1.2 (corpus_sources.json has no regen path; run-all has no sources
     option).
   - "sweep :29-35": partly accurate. post-experiments-sweep.md:29-34 holds items 12-17. Items 15 (redaction) and 16
     (fixtures) are not evidence-route items, and the file has no line 35 content.
   - **Wrong goal: there is no "non-reproduction" to explain.** The corpus entries ran as frozen, and their corpus
     parts are recorded as not estimable (deviation item 42; rc1-disclosure-register addenda).
   - Round 8 already covers the prospective half:
     - MG-1000: freeze-env in the MG-769 pass check;
     - MG-1043: environment mismatch before a call (also R8F29-AC03, master :994);
     - R8F31-AC04 / W14: E42 pair fields (master :887, :1349);
     - W12: recorded call config/program refusal (master :1347);
     - MG-1044: lineage;
     - MG-1051: exact-candidate binding.
2. **User value: low.** It concerns research integrity, not the musician.
3. **Missed risks.** A "reconstruction" run on the regenerated corpus would be a new study. It must never sit in RC1
   tables. It also spends reviewer time on a question the disclosure already answers.
4. **Cheaper variant.** Narrow it to one prospective registration contract for the next study:
   - the record tracked at the freeze SHA;
   - the corpus route named in the registry;
   - the root clean;
   - a planted-mismatch refusal test.

   Fold this into MG-1043/MG-1051 acceptance. No discrepancy matrix is needed.
5. **Rank 8. Size S** (as a fold).

## OPP-13 Coordinated groove and expression

1. **Evidence check.**
   - The folds are accurate: MG-1063..1065 (F18), MG-1066/1067 (F17), MG-1068 (F19). Master §3.2 and R8F18 (master
     :488-496) already define the kick-onset guide.
   - Supporting evidence of the gap: every groove algorithm works on one note list. `gv_correlated_timing` correlates
     onsets within that list only (groove_algorithms.cpp:79-130). Two roles that each get a groove pass therefore move
     independently.
   - `gv_swing_curve` ramps swing from 0 to full across the bars (:121-127). It is not a constant swing, so "explicit
     swing" needs a new or clearly named mode.
2. **User value: high.** Bass and kick that lock together are among the first things a producer hears, and the
   problem survives export to any DAW.
3. **Missed risks.**
   - Byte-identity of every existing strategy when the guide is absent. The master plan asks for this, but ChatGPT
     omits it.
   - Groove applied after the guide can re-split kick and bass.
   - Humanize (pipeline.cpp:491) can undo the alignment.
4. **Cheaper variant.** Run the pop slice first (POP-02 only): pass kick onsets to one bass operation, add one
   post-groove alignment check, and skip 7/8 until after POP-06 (as the master plan already scopes).
5. **Rank 1. Size M** for the pop slice (L for all three slices).

## OPP-14 Ableton round trip, replaced by automated REAPER qualification

1. **Evidence check.**
   - The IDs are accurate: MG-1088..1091 (F22).
   - **The owner dropped OPP-14** (22:25 EST: "i dont want any manual steps in ableton").
   - The automated replacement already exists in large part:
     - cmake/owner/reaper_import.cmake starts REAPER once with a 300 s cap and a done marker;
     - reaper_import_check.lua imports with InsertMedia and reads notes with MIDI_GetNote (:85);
     - mg_repo_check daw-reaper-reports compares the reports.
   - MG-1090 is the scripted edit (MIDI_SetNote) and reimport compare.
   - But R8F22-AC01..04 still say "Manual/human task where applicable" (master :830-833). Master §3.5 has the owner
     confirm the import prompt once and do the export step if automation is not safe. Both are manual steps.
   - MG-1091 still plans an "Ableton manual checklist".
2. **User value: high.** It is the only real-host evidence that the file opens with the same notes, and it needs no
   owner time.
3. **Missed risks.**
   - **Unattended host export.** REAPER's "Export project MIDI" is a dialog action; check this against the installed
     version. If no unattended export exists, read host state through the API instead (MIDI_GetNote, or
     MIDI_GetAllEvts). Label that "host state", not "host export".
   - **The import prompt.** The MIDI import prompt and the tempo-map choice are a manual step. Fix them in a dedicated
     portable REAPER config, not the user's global settings.
   - **Licence.** A REAPER evaluation licence runs out. Continued use is an owner purchase decision.
   - **N2 wording.** Research's own N2 said "regenerate one locked region". That cannot work, because
     regenerateRegion refuses locked tracks (edit.cpp:134). It should say "regenerate an unlocked region next to a
     locked one".
   - **Ableton evidence.** Ableton stays documentation-only, so no Live claim can be made.
4. **Better variant.** Make it one fully scripted loop with no owner step:
   1. Use a portable REAPER config.
   2. Import the song and its stems together.
   3. Apply a fixed list of edits in Lua (one MIDI_SetNote pitch, one velocity, one duration).
   4. Read back every note as a schema-2 tuple (MG-1088).
   5. Compare with the independent SMF oracle against a single-event delta.
   6. Replace "Manual/human task" in R8F22-AC01..04 with "automated host run; missing host = not_run".
   7. Change MG-1091's Ableton manual checklist into a documented-rules check.
5. **Rank 2. Size M.**

## OPP-15 Motif-to-song and phrase contrast

1. **Evidence check.** The folds are accurate: MG-1066/1067 (F17), MG-1070/1071 (F16). motif_transforms.cpp and
   motif_lane.cpp exist. R8F16-AC01..06 and R8F17-AC01..06 already hold the fixtures ChatGPT lists (master :785-799).
   PARTIAL: the transform code was not read line by line.
2. **User value: high.** Going from a kept hook to a full song is the core promise (POP-04).
3. **Missed risks.**
   - R8F16-AC06 and R8F17-AC06 call for a blind owner or volunteer comparison. Keep it to owner listening only (no
     participant study), and never promote on a motif metric.
   - Motif recurrence metrics can be inflated (REV-12: phrase_development inflatable, MG-287).
4. **Cheaper variant.** Pop only: one 8-bar source, the 80-bar POP-04 form, and transforms that already exist. No
   odd-meter work before POP-06.
5. **Rank 4. Size L** (M for the pop slice).

## OPP-16 Matched-resource tool-use vs plan-only ablation

1. **Evidence check.**
   - Manuscript :58-59 (at 463505914): accurate. It says the paper does not test "whether roles or tools help".
   - Existing evidence ChatGPT missed:
     - MG-375 measured both: Claude medium 140/140 merged in each variant, 9.46 vs 21.72 USD (manuscript :1149).
       The ceiling hides any merge difference.
     - RC1 RP-031 runs arm A (one-shot, 1 repair) and arm B (tools, 2 tool iterations) on the same 30 prompts.
       Stage-1 largest-cell costs were A 0.165, B 0.120 USD (rc1-supplement-spend-plan.md:44-49). R-1 adds B seeds
       2-4.
   - "Rather than increasing cost" rests on MG-375 only. In RC1 bench cells, tools were not dearer.
2. **User value: low-medium.** It informs defaults, but no musician sees it directly.
3. **Missed risks.**
   - A and B differ in repair and iteration budget, so an RC1 comparison is descriptive, not matched.
   - Constraint completion near the ceiling gives no contrast.
   - A 20 USD pilot (about 40 cells per arm) is feasibility only.
4. **Cheaper variant.** At $0, after RC1 reports: a descriptive A vs B table from RP-031 (validity, repairs, failures,
   cost per valid plan) with the budget difference stated. Decide on any matched paid arm only after that, under a
   separate dated cap.
5. **Rank 7. Size S** ($0 re-analysis); M if a matched arm is later approved.

## OPP-17 Bound privacy redaction and shared error utilities

1. **Evidence check.**
   - privacy.cpp:33-42 (regex replace loop): accurate. There are 10 sequential regex passes (:168-197).
   - :78 (capText): accurate.
   - :125-129 "deep regex limit": partly accurate. The 1 MiB limit is at :131, and it applies only on POSIX
     (`kRegexBoundsItsComplexity` false, :205-212). On MSVC there is no size bound, only a catch of error_complexity
     (:206-209). That is the cause of the minute-scale runs.
   - "sweep :31": wrong line. The redaction item is post-experiments-sweep.md:32 (item 15); :31 is E42.
   - "UI stalls": inference. Not verified that redaction runs on the GUI thread.
   - Fully covered by MG-1031 (R8F10-AC02: 1 MB+ input with a fake secret at the start, middle and end; master :729)
     and MG-1080.
2. **User value: medium.** It matters only to people who use the AI path, but a leak or a hang there is serious.
3. **Missed risks.**
   - Windows and POSIX take different routes today, so the same text can redact differently per platform. The fix
     should give one platform-independent result.
   - The `[long token]` rule (runs over 256 characters, :125) can remove useful long content.
   - New redaction output moves request bytes and audit fixtures. Version it and keep it away from registered study
     templates.
   - Bundling "shared error utilities" (MG-1023..1027) here makes a grab bag. Keep those separate.
4. **Cheaper variant.** Do MG-1031 as planned. Add a cross-platform equality fixture and a fail-closed size limit.
5. **Rank 5. Size M.**

## OPP-18 Compact album-bible stages with revision continuity

1. **Evidence check.**
   - album.cpp:44-104: accurate (text, motif and strict field checks). But it is not where the truncation is.
   - The 4096 limit is the AB stage of the MG-642 test harness: tests/tools/real_validation.cpp:3304, with 0 repairs.
   - `albumBibleRequest` (prompt_kit.cpp:628) has no product caller. The only call is real_validation.cpp:3593 (plus
     a unit check). The product has no AI album-bible flow to make compact.
   - Sweep :25 (item 7): accurate.
   - Production-strategy §4 (:75-105): accurate.
   - MG-1079 already names "album bible 4096 at :3304".
   - **Likely real cause.** The bible contract is small: title 64, concept 400, 4-8 palette parts and 2-3 motifs
     (prompt_kit.cpp:125-130). Its output should fit well under 4096 tokens, so the cut-off is most likely the model's
     reasoning using the output budget. This is inference: thinking-token use was not verified here. Splitting into
     smaller stages would not fix that.
2. **User value: low** today: no musician-facing album-bible path exists.
3. **Missed risks.**
   - Changing the AB stage changes the stage table of a recorded experiment. That needs a research and owner ruling
     (sweep item 7).
   - A larger limit raises the worst-case reservation per call.
4. **Cheaper variant.** Treat it as OPP-26 only:
   - offline, from the recorded X38/RC1 truncations, check whether reasoning or JSON size used the budget;
   - then a versioned harness stage with an explicit output limit and completion check (MG-1079).

   Build a product album flow only if the owner wants one.
5. **Rank 9. Size S** (harness fix plus analysis); M only if a product flow is wanted.

## Summary

| Rank | OPP | Verdict | Size | User value | Already covered by |
|---|---|---|---|---|---|
| 1 | OPP-13 groove/expression | Agree, pop slice first | M (L full) | high | MG-1063..1068, R8F18 |
| 2 | OPP-14 → automated REAPER loop | Replace manual steps; no owner step | M | high | MG-1088..1091 (AC text still says manual) |
| 3 | OPP-11 context regeneration | Agree, reframe baseline as chord-aware | M | medium-high | MG-1061/1062, R8F15-AC06, MG-1102/1103 |
| 4 | OPP-15 motif to song | Agree, pop only, owner listening only | L (M pop) | high | MG-1066/1067/1070/1071 |
| 5 | OPP-17 redaction | Agree, keep error utilities separate | M | medium | MG-1031, MG-1080 |
| 6 | OPP-10 role-tool preview | Audit first; most exists | M (not L) | medium | workbench review, MG-699, R8F20/21 |
| 7 | OPP-16 tools vs plan-only | $0 re-analysis of MG-375 + RP-031 A/B first | S | low-medium | none (research) |
| 8 | OPP-12 evidence route | Narrow to a prospective contract | S | low | MG-1000, 1043, 1044, 1051, W12, W14 |
| 9 | OPP-18 album bible | Harness issue, likely reasoning budget | S | low | MG-1079, OPP-26 |

### ChatGPT claims that are wrong or partly wrong

1. **OPP-17.** "sweep :31" is the wrong line; the redaction item is :32. The ":125-129 deep regex limit" is POSIX
   only; on MSVC there is no size bound (privacy.cpp:131, :205-212).
2. **OPP-18.** The cited album.cpp:44-104 is not where the 4096 truncation is. That is real_validation.cpp:3304 in the
   MG-642 test harness. The album-bible request has no product caller.
3. **OPP-11.** The "context-free" arm is not context-free: regenerateRegion already passes key, chords, meter and the
   existing register (edit.cpp:138-155).
4. **OPP-12.** There is no non-reproduction to explain. The corpus parts are recorded as not estimable (deviation item
   42). "Sweep :29-35" includes unrelated items.
5. **OPP-16.** The "cost increase" rests on MG-375 alone. In RC1 bench cells the tools arm was not dearer (largest
   cell 0.120 vs 0.165 USD). Existing paired evidence (MG-375, RP-031 A/B) is not mentioned.
6. **OPP-10.** It is presented as new work, but staging without mutation, a review UI and propose-only tests already
   exist.
7. **OPP-14.** It relies on manual Live steps (dropped by the owner). Round 8's F22 acceptance text still carries
   manual steps (master :830-833, §3.5 import prompt and export step).
