# Rounds 1-5 plans: missing and partly-done ideas (part round2-5)

Scope: all 43 files under `docs/lab/engineering/rounds/` (the root file, round2/, round4/, round5/, archive/). Each one was read to its last line. The per-feature `/speckit` prompt lines repeat one template and were checked by script: they hold only each feature's scope and acceptance text.
Totals in ideas.tsv: 878 ideas. 721 ledgered, 73 implemented, 33 partly done, 30 missing, 21 rejected or superseded. All 643 MG features of rounds 1-5 are ledgered.
Rows were merged across rounds where the same idea comes back, and each merged row lists every source.

## Real-world validation that never ran (mocks and offscreen stand-ins only)
- IDEA-4847 (partly done): the owner's Narrator, high-contrast and Axe.Windows checks of the Round 4 and Round 3 surfaces are still open. Only automated scans exist.
- IDEA-4762 (partly done): the DPI 100/150/200% screenshots on the real host exist only as a capture mode outside CTest.
- IDEA-4774 (partly done): real MIDI input and output have not been checked on a device. Only virtual loopMIDI notes exist.
- IDEA-4156 (partly done): the clean Windows VM install exists only as an owner tool, and no run is recorded.
- IDEA-4777 (missing): a workspace archive has never been restored on a clean machine without credentials or DPAPI.
- IDEA-4423 (partly done): projectM is still `not_performed` in visual.cpp, and the live integration has not been seen.
- IDEA-4421 (partly done): local A6000 inference and provider orchestration were never profiled, and the MG-289 spec says so.
- IDEA-4974 (partly done): Qwen thinking control is checked only against the model card, not in LM Studio.
- IDEA-4779 (partly done): the release-readiness gate still waits on the owner approvals and real validation.

## Measured-benefit claims without a measurement
- IDEA-4848 (partly done): the prompt-kit and songwriter-guide A/Bs have protocols but no result. No benefit can be claimed for MG-625 or MG-628 until they run.
- IDEA-4973 (missing): nobody has measured whether the specialist roles in the AI song flow help.
- IDEA-4926 (missing): the effect of the Claude effort level on musical quality is unknown. The automatic effort is only a default.
- IDEA-4873 (partly done): the UI says tools cost "about 2x", but that figure is not tied to a measured cost ratio.
- IDEA-4159 (partly done): the engine quality campaign with published latency, memory and uncertainty distributions was never confirmed.
- IDEA-4959 and IDEA-4778 (partly done and missing): the owner's blind listening and walkthrough feedback have no recorded sub-gate.

## Calibration and research sources
- IDEA-4965 (missing): the melody guard bands, song-metric ranges and genre-preset bands were set from single examples or synthetic output. They need a real corpus.
- IDEA-4970 (missing): the derived and neutral analysis weights for each preset are still uncalibrated (36 derived, 6 neutral).
- IDEA-4967, IDEA-4972, IDEA-4930 (missing): stronger primary sources are needed for trap and tempo bands, album motif recurrence and rater reliability, and two HCI papers are still unregistered.
- IDEA-4931 (missing): the vendor API and retention facts are frozen snapshots from 2026-11-30 and 12-01, with no process to recheck them.

## Product gaps (studio and engine)
- IDEA-4872 (partly done) and IDEA-4990 (missing): the provider hand-off dialog is built and documented, but nothing opens it. A reachability check would catch dialogs like this.
- IDEA-4980 (missing): the Studio 2.0 File menu has duplicate access keys (Alt+F,P and Alt+F,R). The duplicate-key check scans only the classic window.
- IDEA-4874 and IDEA-4875 (missing, simplification): two AI composing paths still exist (the in-memory Composer session and the song session), and the catalogue's "retire" list is still empty.
- IDEA-4896 (partly done): the production MIDI and production bundle exports have no page home.
- IDEA-4924, IDEA-4927, IDEA-4928 (partly done): resume does not cover single requests made outside a tool loop; tokens are not counted locally before sending; and nobody is told when a model is deprecated.
- IDEA-4929 and IDEA-4933 (partly done and missing): there are no pull-style first-use tips, and the command palette has no recent or by-use ranking.
- IDEA-4966, IDEA-4968, IDEA-4969, IDEA-4971 (missing): degenerate pad and bass lines are not guarded; prompt aliases have no fuzzy or multi-language matching; the genre fallback notice does not name the genre; imported MIDI gets no section inference.
- IDEA-4375 (partly done): MGL has only version 1 and refuses to migrate, so there is no path between language versions.
- IDEA-4395 (missing): there is no networked MCP transport (stdio only, which was "initially" the plan).
- IDEA-4714 (missing): the portable archive and the transcripts have no encryption.
- IDEA-4141 and IDEA-4142 (partly done): there is no mobile or iOS path and no fractal-animation or encoded-video bridge. Linux, macOS and the projectM feed are done.

## Accessibility
- IDEA-4901 (missing): text contrast is not measured on the custom-drawn canvases or on colours set only in stylesheets.
- IDEA-4903 (missing): the reading-order rule covers only dialogs, not panels inside the main window.
- IDEA-4958 (missing): the Axe.Windows errors from the Qt UIA bridge (TabItem Invoke, empty corner-cell rectangle) are not fixed.
- IDEA-4902 (partly done): the screenshot run does not capture under a Windows contrast theme.

## Process and governance tooling
- IDEA-4155 (partly done): the three-attempt repair-loop limit is written in the constitution, but nothing enforces it.
- IDEA-4154 (partly done): there is no single evidence-class field (mocked, simulated, real model, device, DAW, VM) in the ledger.
- IDEA-4168, IDEA-4392, IDEA-4166 (partly done): the gate has no per-feature source or fixture hash comparison, no independent per-feature review step, and no "analyze must be clean before implement" rule.
- IDEA-4183, IDEA-4184, IDEA-4372 (partly done): the DAW report checks pass when they hold nothing instead of saying not_run, and only REAPER has an automated import check.
- IDEA-4760 (partly done): the versioned test-to-requirement mapping is parked (DV-04).
- IDEA-4161 (partly done): the spec template has no explicit non-goals or negative-requirements section.
- IDEA-4922 (missing): the Release ctest time of the consolidated test runners was never compared with the 500 s baseline.
- IDEA-4923 (partly done): the open Round 3 carry-over items are not tracked as one list.
- IDEA-4938 (missing): MG-962's open items D16 and D18 have no disposition.

## Stale documentation
- IDEA-4963 (missing): the Round 5 handoff and migration pages still name removed tools (scripts/ledger.py, run-gates.ps1).
- IDEA-4962 (missing): there is no Round 5 checkpoint under .autonomy/checkpoints.
- IDEA-4870 and IDEA-4871 (missing): the panel-reference header links to the wrong catalogue path, and a purpose text still says "five workspace tabs".
