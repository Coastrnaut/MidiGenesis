# rr-s14 missing and partly-done ideas (docs/lab/reference cli, evolution and guides, pin f91f77541)

## Generate: what the engines and prompts can express
- R-IDEA-31446 (missing): prompts ignore tempo words and a stated metre such as "in 7/8"; a musician's metre request is lost unless a preset carries it.
- R-IDEA-31430 (partly done): generate --preset applies a profile's metre, but there is no explicit --metre option and the guide still says 4/4 only.
- R-IDEA-31413 (partly done): templates cannot encode key changes, so a "lift" chorus or a sonata key plan stays a name only.
- R-IDEA-31432 (missing): the jazz blues profile has twelve-bar form but no twelve-bar blues harmony.
- R-IDEA-31468 (missing): engines write about 280 same-key overlaps in the reference song that export must rewrite; fixing them at the source keeps score and file equal.
- R-IDEA-31429 (partly done): pipelines stop at 64 bars and do not commit to a workspace song directly.
- R-IDEA-31465 (partly done): batch campaigns, the album bible request and similar core pieces have no user command.

## Edit: variation tools and the piano roll
- R-IDEA-31404 (missing): mutation operators use quarter-note grids and the main key, so compound-metre accents and post-modulation snapping are wrong.
- R-IDEA-31405 (missing): diversity search turns unknown descriptors into 0.5, which silently biases novelty and grid placement.
- R-IDEA-31428 (missing): browser A/B compares previews out of context, ignoring clashes with the song's chords and tracks.
- R-IDEA-31442 (partly done): no scope selector or snap toggle in the roll, and three roll keys are missing from the keyboard map.
- R-IDEA-31443 (partly done): naming a version, creating a branch and comparing two versions by id exist only as services.
- R-IDEA-31406 (partly done): critic-guided search did not beat random mutation on most seeds; no real-model arm and no test.

## Hear and judge
- R-IDEA-31434 (missing): FluidSynth refuses some non-ASCII SoundFont paths and the CLI cannot render with it.
- R-IDEA-31436 (missing): no real judge flip rate exists, so the judge's position bias on music is unknown.
- R-IDEA-31403 (missing): adherence chord fit uses an uncalibrated 0.5 threshold and stays out of the outcome.
- R-IDEA-31463, R-IDEA-31467 (partly done): preview audibility and EP or album cost rest on no or one observation.

## Recover and keep work
- R-IDEA-31411 (partly done): the older composer panel stages in memory, outside the single durable workspace service.
- R-IDEA-31456 (missing): File > Open cannot open a song folder.
- R-IDEA-31452 (missing): two transcript and audit stores coexist (app-data files and the project).
- R-IDEA-31439 (missing): audit rows are append-only by convention; edits to the project file go undetected.
- R-IDEA-31408 (missing): the lost-proposal resume path was never exercised by a real model.

## Export
- R-IDEA-31466 (missing): midi-export does not create its output folder.
- R-IDEA-31460 (partly done): export, import, export is not byte-identical; lost score-only fields are not listed.
- R-IDEA-31416 (partly done): no clean-VM launch of the package.

## Providers, privacy and security
- R-IDEA-31448 (partly done): a test-only local-fallback helper and its guide text contradict the no-automatic-switch rule.
- R-IDEA-31401 (partly done): the studio CLI cannot reach a loopback local model with the same consent and budget path.
- R-IDEA-31449 (partly done): capabilities are never probed, so a bad declaration fails mid-run.
- R-IDEA-31450 (partly done): no studio editor for the role routing table.
- R-IDEA-31451 (partly done): the injection screen is a fixed English phrase list with no measured miss rate.
- R-IDEA-31454 (missing): LM Studio MCP settings that can expose files are not reported.
- R-IDEA-31437 (partly done): the offline probe polls and could miss very short connections.
- R-IDEA-31440 (missing): the second-account transcript check is owner-only and unrecorded.
- R-IDEA-31410 (partly done): the preflight token estimate is not an upper bound.
- R-IDEA-31409 (partly done): tool-use versus plan-only effect is unmeasured.
- R-IDEA-31455 (partly done): provider statements were checked once, on 2026-11-30.

## Documentation and tooling drift
- R-IDEA-31415 (missing): lab copies of seven guides differ from the public guides (the lab build guide is still Windows-only); one home per guide.
- R-IDEA-31400 (partly done): the studio action audit still marks passed features as planned.
- R-IDEA-31438 (partly done): the threat register lists passed mitigations as planned, so the threat model shows T01 and T20 open.
- R-IDEA-31461 (missing): troubleshooting says governance tests need Python.
- R-IDEA-31412 (missing): the AI composer guide omits per-edit undo.
- R-IDEA-31444, R-IDEA-31457 (partly done): guide status lines lag MG-540 and MG-609.
- R-IDEA-31417, R-IDEA-31418 (partly done): runners lost resource sampling; no long campaign has been run.
- R-IDEA-31423 (missing): no Qt-free SQLite adapter; ADR R3-0001 still Proposed.
