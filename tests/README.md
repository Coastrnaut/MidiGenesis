# Test data: what the folders hold

What this is: one page with the notes that lay beside the test data, one part for each folder.
How to run it: nothing to run here; the tests that each part names read the data (all tests: `ctest --preset windows-msvc-release`).

Where a part tells you how its data was made, keep to that when you change the data, and change the part in the same commit. Notes that a test
reads, or that belong to data frozen by a checksum, still lie in their own folder.

## MG-695 album checks (R6-056)

Folder: `tests/album/checks/`

What this is: the album checks tests: every declared album constraint is measured on the realised tracks.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed in the
table below.

Checks that every declared album constraint is measured on the realised tracks
(contract: `specs/695-mg-695-album-checks-palette-signature-arc-baseline-and/contracts/album-checks.md`).

| Test | Source | What it proves |
|---|---|---|
| `core.r6_album_palette` | `album_palette_check.cpp` | a program outside the declared palette on a pitched part is reported (album track, song part, program); drums never; clean tracks give no flag; the harmonic signature is found with the bar of its first chord, a miss is reported |
| `core.r6_album_arc_shuffle` | `album_arc_shuffle_check.cpp` | the arc baseline of a chosen order profile (classic-v1, rise-v1, arch-v1) against all 720 orders of 6 tracks (or 10,000 seeded orders above 8 tracks); best order percentile >= 99 and worst <= 1 for classic-v1; "no profile chosen" without a profile; the stored `order_profile` survives commit and reopen and is named in the export manifest |
| `core.r6_album_dup_screen` | `album_dup_screen_check.cpp` | every pair of produced tracks in the MG-743 interval representation; a transposed copy is flagged at the provisional 0.5 threshold, no unrelated pair is; threshold value and status are stated |

Fixtures: the frozen R6-004 songs (`tests/fixtures/r6/main/songs`, compiled with seed 20261203), the MG-629 album
fixture and readings built in the tests. No goldens, no hashes. Offline; Qt-free core.

## MG-691 (R6-069) studio album, export, analyze and metrics tests

Folder: `tests/cli/studio/album_export/`

What this is: the tests of the studio album, export, analyze and metrics commands.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

- `studio_album_export_check.cpp`: `core.r6_studio_export_manifest` (mode `export`) and `core.r6_studio_album`
  (mode `album`), Qt-free, in process on an in-memory persistent host.
- `r6_studio_analyze.cmake`: `cli.r6_studio_analyze` through `midigenesis_ws` (temporary project) and
  `midigenesis_studio_core`.

Fixtures: the frozen R6-004 songs `tests/fixtures/r6/main/songs/main-01.mgl`, `main-02.mgl`, `main-03.mgl` (MG-659;
LLM-written plans, provenance in tests/fixtures/r6/README.md). Album files are written by the tests from those songs.

## Kill-census scripts (MG-697, R6-070)

Folder: `tests/cli/studio/script/census/`

What this is: one hand-written studio script per fixture song, used by the kill-census script test.

One authored script per R6-004 song (`tests/fixtures/r6/main/songs/main-NN.mgl`), written by hand for
`cli.r6_studio_script_kill_census` and the script tests: five lines (read the head, lock a bar region, add a note,
lock a second region, add a second note), each writing line chained to the previous line's revision with
`{"$ref": "N.revision"}`. File parameters are relative to that folder (the tests run with it as working directory).
Bars, pitches and velocities differ per song. No copied music; offline.

## MG-676 (R6-023) archive data-only renders

Folder: `tests/core/r6_archive/`

What this is: the tests of the data-only renders inside a portable archive.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the two tests are named below.

`core.r6_archive_data_only` and `core.r6_archive_cross_version` check the data-only renders of a portable archive
(`renders/<revision-id>.mid`, `renders/<revision-id>.notes.json`, `renders/index.json`; contract:
specs/676-mg-676-archive-data-only-renders-and-cross-version-fixt/contracts/archive-renders.md).

| File | Role |
|---|---|
| `r6_archive_checks.h` | Shared checks and the independent SMF reader (no MidiGenesis code parses the MIDI oracle). |
| `r6_archive_check.cpp` | Qt-free program (mg_core_tests), registered when the build has no Qt (core-only presets). |
| `r6_archive_sqlite_check.cpp` | Full-build program (mg_qt_tests): the Qt-free checks plus real SQLite exports with renders on and off, inspection and import, and the re-render of the committed fixture's archived snapshot. |
| `archive_replace_check.cpp` | Full-build program (MG-1282): `core.archive_replace_existing` (a failed replace keeps the old archive and gives the system's reason; without replace, a file that appears just before the last step is kept) and `core.archive_manifest_not_saved` (the old export manifest is removed when the new one was not saved; a folder that could not be flushed is only a warning). |

The committed fixture lives in `tests/fixtures/r6/archive/` (the part "Cross-version archive fixture" below has the commands that wrote it). Both
tests pass with `r6_archive_check: OK`; a core-only build prints that scenario 2.3 (project store) is skipped.

## Fresh export fixture

Folder: `tests/daw/fixtures/fresh_export/`

`song.mid` and the three reports were written from one hand-typed note table. No DAW ran: every report says so in
`reaper_version`. They describe what REAPER would report for a correct import, in the format of
`tools/daw/reaper_import_check.lua` (schema 2), so the comparison can be checked without REAPER.

Song: 480 ticks per quarter note, 4/4 for two bars and 3/4 for two bars, 120 BPM and then 100 BPM from bar 3, one marker
"Verse" at bar 3 (tick 3840), end at tick 6720.

| Track | Channel | Program | Notes (start-end pitch/velocity) | Controllers |
|---|---|---|---|---|
| Keys | 1 | 4 | 0-480 60/90, 480-960 64/80, 960-1440 67/85, 1920-2880 72/95, 3840-4320 65/88, 4320-5040 69/70, 5280-6720 60/100 | pedal (64) 127 at 0, 0 at 1920 |
| Bass | 2 | 33 | 0-960 36/100, 960-1920 43/90, 1920-3360 41/92, 3840-5280 36/98, 5280-6240 43/84 | none |

The test `daw.reaper_schema2_exact` exports `song.mid` with `midigenesis midi-export`, prepares the run with
`cmake/owner/reaper_import.cmake` and compares the new files with `reports/`.

## Code-generation scanner fixtures (MG-639)

Folder: `tests/fixtures/autogen_guard/`

What this is: input files for the code-generation scanner test; they are never compiled.

Inputs of `build.autogen_guard` (tests/cmake/autogen_guard_test.cmake). They are never compiled: each file only
exercises `mg_sources_need_autogen` (tests/cmake/MidiGenesisTestRunners.cmake).

| File | Expected |
|---|---|
| plain.cpp | no generation needed |
| comment_only.cpp | no generation needed (mentions QObject, no macro) |
| qobject.cpp | needed (Q_OBJECT) |
| gadget_header.cpp | needed (Q_GADGET in the same-name header gadget_header.h) |
| moc_include.cpp | needed (includes a generated .moc file) |
| ui_include.cpp | needed (includes a generated ui_ header) |
| namespace.cpp | needed (Q_NAMESPACE) |

## Claude Code CLI backend fixtures (MG-1205..1209)

Folder: `tests/fixtures/claude_cli/`

What this is: hand-written Claude Code stream examples replayed by the fake claude program in tests.

Hand-written stream-json examples in the documented Claude Code shapes (research.md R4 of spec 1205; stream fixtures of MG-1207 cover each parse outcome). They contain no
real prompt, reply, account or credential data. They are replayed byte for byte by the fake claude executable
(tests/tools/fake_claude_cli.cpp); every result made from them is a mock and never evidence.

## MG-1146 planted fixtures (tests only; fake values, not a study protocol)

Folder: `tests/fixtures/gen1146/`

What this is: planted guard-list fixtures for the generation tests.

| File | Planted case | Expected |
|---|---|---|
| guard-families.json | good list (groove, pitch) | loads |
| guard-families-bad-unsorted.json | families out of order | gen.guard_list_invalid |
| guard-families-bad-duplicate.json | a family listed twice | gen.guard_list_invalid |
| guard-families-bad-unknown.json | a family that is not a MetricSpec::family | gen.guard_list_invalid |
| shared-facts.txt | constraint section with the two window rules and planted.pitch_range | real tool set passes; an undeclared id or other text gives gen.hidden_constraint |

Missing file and sha256 mismatch are planted by the tests themselves (gen.guard_list_invalid).

## MG-632 listening-loop fixtures (synthetic)

Folder: `tests/fixtures/listening_loop/`

What this is: synthetic listening-loop fixtures: placeholder clips and a hand-written answer key.

Everything here is a labelled synthetic test fixture. No one listened to anything:

- `clips/*.clip` are placeholder bytes written for the test (not audio, not music).
- `key.json` is a hand-written answer key (4 variants, 6 pairs, 2 repeated pairs with sides swapped).
- `sheet-synthetic.csv` carries provenance `synthetic-test`; its choices were written by hand to give a known
  oracle (v1 wins all 4 of its comparisons; trial 7 repeats trial 1 consistently, trial 8 repeats trial 2
  inconsistently, so the consistency rate is 1 of 2). It is never owner listening and is never imported into a song.
- `sheet-blank.csv` is the unrated sheet; `sheet-bad-provenance.csv` and `sheet-other-package.csv` are refusal cases.

The key lives beside the sheets here only because these are test fixtures; a real package keeps the key outside the
listening folder (`midigenesis listen package` refuses a key path inside it).

## MG-1127 defaults-identity golden

Folder: `tests/fixtures/mg1127/`

What this is: the defaults-identity golden of the full-song mock runs.

`defaults-identity.json` holds, per variant (`plan_only`, `tool_use`), the sha256 over the requests the scripted mock
adapters received (one flattened string per request, each followed by `\n`) and the final song hash (`report.final.hash`)
of a mock local `real_validation fullsong` run with no MG-1127 option: `--provider local --model fake-local-model
--mock yes --windows first-window-per-track --repairs 1 --critique 0` (default script `ok`).

Captured once with `MG1127_WRITE_GOLDEN=1`, running only the CTest test `fullsong.fsa_resume_identity`, on feat/mg-1127-1133-gen at
693968022 plus the test program only (no change to tests/tools/real_validation.cpp yet), each variant run twice with equal
values. Every later run of `fullsong.fsa_resume_identity` compares against it (FR-008). Never regenerate it after the
feature's code change; a mismatch means the defaults changed.

## MG-1147 fixture sets (synthetic, hand-made; no copied music)

Folder: `tests/fixtures/mg1147/`

What this is: two synthetic sets of window snapshots for the replay and mock completeness tests.

Two disjoint sets of 16 F16 window snapshots (4 tracks x 4 sections) for `gen.replay_no_cache` and
`gen.mock_f16_complete`. Each `set-*/windows.json` holds:

- `snapshots`: the 16 validated snapshots (cell id, window id, window index, eight pitches, shared facts); the test
  serializes each one and stores it by its sha256, so no snapshot hash is shared between the sets (different cell ids
  and pitches);
- `calls`: the scripted call per window (tool `window_pitches`, arguments `{"window": id}`; the same arguments in both
  sets, so a planted cache hit from set A answers set B's call);
- `seed`: the run seed of the set.

The pitches are random integers in 36..83 from a fixed generator seed (11 for A, 29 for B). Not a study protocol.

## MG-1212 fake CLI session scripts (synthetic)

Folder: `tests/fixtures/mg1212/`

What this is: hand-written session scripts for the fake Claude Code program used by the bridge tests.

Hand-written scripts for the `cli_bridge_fake_claude` test program (tests/tools/cli_bridge/bridge_fake_cli.cpp). They are
not recordings of a real CLI or a real model; every run with them is `mock: true`. Keys: `turns` (each `text` and
`calls` of `{name, input}` with bare tool names), `final` (end-turn text), optional `model` (reported model), `session`,
`no_result`, `resume_final` (answer of a `--resume` final turn), `init_extra_tools` (extra session-start tool names).

## MG-1214 fixtures (synthetic)

Folder: `tests/fixtures/mg1214/`

What this is: synthetic request and stream fixtures for the test that sends thinking blocks back unchanged.

Hand-written in the shapes documented by the Claude Messages API (thinking with signature, redacted_thinking, text,
tool_use; the streaming events content_block_start, thinking_delta, signature_delta). They are synthetic: no real
request was sent and no real model wrote them. The thinking text holds the planted marker `PLANTED-THINKING-7f3a` so the
privacy test can search for it.

- message_thinking_tool_use.json: thinking + text + tool_use, stop_reason tool_use
- message_redacted.json: redacted_thinking + tool_use, stop_reason tool_use
- message_end.json: thinking + text, stop_reason end_turn
- stream_thinking_tool_use.sse.txt: the same answer as message_thinking_tool_use.json, as SSE events
- body_no_thinking.json: the request body the pre-MG-1214 builder produced for the no-thinking conversation in the test

## Section ENERGY velocity fixtures (MG-894)

Folder: `tests/fixtures/mgl/energy/`

What this is: hand-built plans for the section energy velocity tests.

Hand-built MGL plans written for MG-894 (no copied music; not the R6-004 songs, E03 output or the sealed holdout).
`@ENERGY@` is replaced by the check program with nothing (no section ENERGY) or `; ENERGY a` / `; ENERGY a TO b`.

- `grid.mgl.in`: one 4-bar section, C major, 100 BPM, 4/4, C | Am | F | G; lead `contour_arch`, bass `bass_octave`,
  drums `drums_rock` at `PARAM velocity = 0.8` (MG-653 loudness option, so its accents stay below 127 at energy 1). Used for the ENERGY grid 0.0..1.0 (core.r6_energy_velocity_monotone, cli.r6_energy_velocity_export).
- `ramp.mgl.in`: the same section with a lead playing a THEME of identical quarter notes (C5), so only the energy factor
  moves the velocity. Used for the rising and falling ramp checks.

## MG-619 plan lint fixtures

Folder: `tests/fixtures/mgl/lint/`

What this is: plan lint fixtures: pilot plans, their reconstructions and lab song plans.

- `p0/final_*.mgl`: the four final pilot P0 plans, copied unchanged from `docs/lab/ep-pilot/` (research lead, 2026-12-02).
- `p0/r0_*.mgl`, `p0/r1_*.mgl`: **reconstructions** of the P0 round-0/round-1 plans (the lab did not commit them), each
  differing from its final plan only in the lines named by the revision log of `docs/lab/ep-pilot/REPORT.md` section 2.
- `songs2/*.mgl`: the eight final lab songs2 plans, copied unchanged from `docs/lab/songs2/`.
- `p1a/*.mgl`: original plans reproducing the deterministic refusal classes of pilot P1a (`docs/lab/p1/RESULTS.md`); the
  refused Qwen text was not kept (F-P1-2), so these are not model output.
- `rules/<rule>_{pos,neg}.mgl`: one plan that triggers each lint rule and one that does not.

All plans are project material (original MGL written for MidiGenesis; no copied songs).

## E32 part-2 album briefs (chore C59)

Folder: `tests/fixtures/r6/album-briefs/`

What this is: the generated album briefs of experiment E32, part 2.

Generated by `mg_evidence fixtures e32`; rules, seeds and limitations: [album-reuse/README.md](fixtures/r6/album-reuse/README.md).

## Cross-version archive fixture (MG-676, R6-023)

Folder: `tests/fixtures/r6/archive/`

What this is: a portable archive written once by an older build, used by the cross-version archive test.

`v1-main-01.mgarchive` is a portable archive written once by the MG-676 build (commit in `expected.json`) from the
R6-004 fixture song `../main/songs/main-01.mgl`, through the product CLI:

```text
midigenesis_ws import tests/fixtures/r6/main/songs/main-01.mgl --into <tmp>/p --json
midigenesis_ws studio export --project <tmp>/p --format archive --out <tmp>/out --json
```

The committed bytes are the reference (an archive is never byte-reproducible: its id and time are new each time), so
the file is never regenerated. `core.r6_archive_cross_version` opens it with every later build: every entry's size and
SHA-256 against the archive manifest, the data-only renders (`renders/index.json`, `renders/<rev>.mid`,
`renders/<rev>.notes.json`) read without the project database and checked against `expected.json` and an independent
MIDI reader, and, in full builds, inspection, import and a re-render of the archived snapshot that must give the same
render bytes. A build that can no longer read this archive fails the test; a deliberate format change bumps the
fixture (a new `v2-...` file beside this one), never an edit of this one.

Size: 641 671 bytes, of which the renders are 152 kB (one head: 10 228 bytes of MIDI and 141 909 bytes of note list).
The renders are readable with any ZIP tool, a MIDI player and a JSON parser.

## MG-669 screen fixtures

Folder: `tests/fixtures/r6_screen/`

What this is: small original plans and the expected result for the `studio screen` test.

Written for MG-669 (R6-008); original material, no copied music. `song.mgl` is a 12-note lead line, `transposed.mgl`
the same line up a perfect fourth (+5 semitones), `unrelated.mgl` an arpeggio in steady quarters with no 6-gram in
common. `refs.json` is the references manifest for `studio screen`; `golden_screen.json` the expected result
(input hashes replaced by placeholders).

## MG-620 fixtures

Folder: `tests/fixtures/round5/mg620/`

What this is: two plan variants that differ only in how the hook line follows the harmony.

Copies of `tests/fixtures/round5/pre-repair/pop_bright_window.mgl` (MG-616 pin, text sha256 31a074ea...) that differ
only in the HOOK_LINE track: `FOLLOW HARMONY chorus` (snap, the default) and `FOLLOW HARMONY chorus TRANSPOSE`.
Used by the quickstart and the evidence measurement with `docs/lab/songs/fit.py`; the core check
`core.mgl_theme_follow` derives the same variants from the pinned file in memory.

## Screen-mode fixtures (MG-1241..MG-1245)

Folder: `tests/fixtures/screen_modes/`

Original material written for the screen-mode cases of `tests/cli/studio/screen/screen_modes.cmake`; no copied music.

- `song.mgl`, `transposed.mgl`, `unrelated.mgl` and `refs.json`: the same notes and sources as the MG-669 screen
  fixtures, kept here so every screen-mode case reads one folder.
- MG-1242: `bg_scale_a.mgl` and `bg_scale_b.mgl` are background pieces (scale runs in steady quarters);
  `refs_background.json` declares them as the background corpus; `refs_background_bad.json` declares a background
  piece with a refused provenance.
- MG-1243/MG-1244: `long_ref.mgl` is a 64-bar line (fixed pseudo-random generator, seed 12345); `quote_song.mgl` quotes
  its bars 9-10 up three semitones at bars 3-4 between low quarters; `refs_long.json` lists the long line.
- MG-1245: `refs_qd_pop.json` approves the project-owned `../mgl/genres/pop.mgl`, so a search from that song flags its
  near copies; `refs_qd_unrelated.json` lists only the unrelated line, so it flags nothing; `refs_qd_bad.json` lists
  `song.mgl` with the refused provenance `scraped`, so the search stops with exit 5.

## Kept files

Folder: `tests/governance/r8/`

What this is: a note on the files kept in that folder because pinned hashes name their paths.

The tests of that folder moved to `tests/governance/repo_structure/` (MG-1188; old and new paths in
`docs/lab/history-words/engineering-path-map.tsv`). The three files left here hold sha256 values registered by path in
`tests/fixtures/pins-manifest.json` (MG-1187 owns that file), so they keep their path: `mg965_reconciliation.tsv`,
`recorded_history.cmake` and `resources_digests.cmake`.

## Scripted journeys (MG-683)

Folder: `tests/journeys/`

What this is: the scripted offline journeys through the built programs.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the journeys run on fresh
workspaces.

`journeys.cmake` runs the CTest `cli.r6_journeys`: two offline journeys through the built executables on fresh
workspaces under the test build folder.

- Command line (`midigenesis_ws`, `midigenesis`): brief main-01 (tests/fixtures/r6/main) through plan lint, plan apply,
  song.mid, adherence, originality screen (tests/fixtures/r6_screen/refs.json), reproduce, song.mgproj and the export
  report; then, on a second workspace, an offline compose, a promotion preview and the promotion into main.
- MCP (`midigenesis_ws_mcp` over stdio, four server runs): song.info, mgl.lint, plan.replay, song.compose_draft;
  song.info; song.promote preview; song.promote apply and song.info.

Each step becomes `<step> <field>=<value>` lines of deterministic fields (no revision or workspace ids, which carry
wall-clock time), compared with `r6/goldens/cli.txt` and `r6/goldens/mcp.txt`. The plan file's own sha256 depends on the
checkout's line endings and appears as `<plan-file-sha256>`. The run also checks 4 cross-path equalities, provider
calls 0, and self-tests the comparison with one planted golden change. Transcripts: `<work>/cli-transcript.txt` and
`<work>/mcp-transcript.txt`.

Update the goldens only after an intended product change, then review the diff:

```text
cmake -DWS=<bin>/midigenesis_ws.exe -DMCP=<bin>/midigenesis_ws_mcp.exe -DLEGACY=<bin>/midigenesis.exe -DREPO=<repo> -DWORK=<dir> -DUPDATE_GOLDENS=ON -P tests/journeys/journeys.cmake
```

## Kept goldens

Folder: `tests/journeys/r6/`

What this is: a note on the journey golden files kept at this path.

`goldens/cli.txt` and `goldens/mcp.txt` keep this path because `tests/fixtures/pins-manifest.json` and `.gitattributes`
name it. The journey driver moved to `tests/journeys/journeys.cmake` (MG-1188).

## mg_ledger writer corpus (MG-837, R6-261)

Folder: `tests/ledger_cpp/fixtures/`

What this is: the writer corpus and other fixtures of the `mg_ledger` tests.

`writer-corpus.json` holds the value shapes the real ledger lacks: non-canonical spacing, floats in fixed and
exponent form, overflow to infinity, NaN/Infinity, negative zero, a 30-digit integer, control characters, raw and
escaped non-ASCII text, an astral character as raw UTF-8 and as a surrogate pair, lone surrogates, quotes and
backslashes, empty and nested containers, and duplicate keys.

`writer-corpus.expected.json` is what the writer of the retired scripts/ledger.py (deleted by MG-870) (`json.dumps(d, indent=2) + "\n"`, LF line ends) makes of
it. It was written once with:

```
python -I -c "import json; t=open('writer-corpus.json',encoding='utf-8').read(); open('writer-corpus.expected.json','wb').write((json.dumps(json.loads(t),indent=2)+'\n').encode('ascii'))"
```

`governance.r6_ledger_cpp_roundtrip` requires `mg_ledger roundtrip` to reproduce it byte for byte. `compact.json` is
the negative input of `governance.r6_ledger_cpp_negative`: it is not in the writer's form, so a round trip must
change it.

`utf8-bom.bin` (MG-838) is the three bytes of the UTF-8 byte order mark (`EF BB BF`); record case 05 prefixes a gate
manifest with it (CMake cannot write those bytes from a string literal).

`gate-manifest-MG-828.json` and `gate-manifest-MG-137.json` (owner 2026-12-05) are byte copies of the recorded gate
manifests `.autonomy/evidence/MG-828/20261204T213846Z/manifest.json` (MG-836's first evidence entry, used by the record,
set and lint cases through `_mg838.cmake`, and by the MG-870 commands cases through `_mg870.cmake`) and `.autonomy/evidence/MG-137/20261130T154128Z/manifest.json` (MG-144's,
used by validate cases 15-17). `.autonomy/evidence/` is local only (not in git), so the cases read these copies.

## NE5' Q10 fixtures (MG-1149)

Folder: `tests/oracles/ne5/q10/`

What this is: the lineage and receipt fixtures of the independent NE5 endpoint.

Used by the CTest `ne5.lineage_receipts` (`../Q10LineageReceipts.cmake`) and by the `mg_oracle_ne5` subcommands
`freeze`, `q10`, `set` and `check` (specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors/contracts).

| Folder or file | Holds |
|---|---|
| `inputs/` | byte copies of q10-rule-v2.md and q10-cases-v2.md (research/paper 430ab711d) and `SOURCE.md` with their sha256 |
| `cases/<Q10-ID>/` | one case directory per song row of q10-cases-v2.md (45): records, `answers/`, `hex/song.hex` and `song.mid` |
| `sets/<Q10-Pxx or Q10-Sxx>.set` | pilot (5) and sensitivity (4) dry runs: `cell <cell_id> <arm> <case> <role> <other failing checks>` |
| `expected.tsv` | the expected Q10, cause and flags per song row, verdict per pilot set, membership per sensitivity set, transcribed by hand from q10-cases-v2.md; its header pins that file's sha256 |
| `planted/expected-x02-swap.tsv` | Q10-X02: expected.tsv with the causes of Q10-R7-6d and Q10-R7-3a swapped; `check` must report 2 mismatches |
| `manifest.sha256` | sha256 of every file under `cases/` and `sets/` |

The whole folder is checked out byte for byte (`-text` in .gitattributes): answer bytes, record hashes and the input
copies are compared by sha256.

### Adding a case

1. Make the case directory to contracts/q10-input-records.md: `song.json`, `ne5-song.json`, `run.json`, the JSON Lines
   records, `answers/<w>.txt` with their sha256 in `answers.jsonl` and `wire.jsonl`, and `hex/song.hex` typed by hand.
2. Derive `song.mid` with `mg_oracle_smf --hex2mid hex/song.hex song.mid` and add every new file's sha256 to
   `manifest.sha256`.
3. Write the expected row in `expected.tsv` by hand from the case file, never from a checker run.

### Operating rules

- No run during a quiet window (the marker `.claude/worktrees/build-tokens/quiet-window` in the main checkout).
- No run on study core or extension cells before their last end record (design v6.9 §11); this feature runs on these
  fixtures only. The checker refuses any path with a `MidiGenesis-out` or `r6-holdout` component.
- Per-arm counts are written only to set reports, never to the console (Q sealing).
- The oracle-independence reviewer (RT), not the writer, recomputes the expected values before any F0 row 10 `PASS`.
  Open item for RT and research: the Q10-X04 flags (see the comment in expected.tsv).

## MG-702 album arc tests

Folder: `tests/r6/album_arc/`

What this is: the album arc tests and their fixture albums.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

- `r6_studio_album_arc.cmake` - CTest `cli.r6_studio_album_arc`: `midigenesis_ws studio album arc` on the fixture
  albums below (score, percentile, orders compared, golden `result.arc`, reruns byte-identical, no profile chosen,
  refusals). Registered only when `midigenesis_ws` is built.
- `order_profiles_frozen.cmake` - CTest `governance.r6_order_profiles_frozen`: the frozen catalogue
  `docs/lab/engineering/rounds/round6/contracts/order-profiles.md` (sha256 in `order-profiles.frozen.json`).
- `fixtures/*.json` - `mg.album/1` albums without song versions (planned energies only, margin 0.05), so the best and
  worst orders are known by construction: `rising6` (energies 0.1..0.6 rising: rise-v1 score 0, the best),
  `falling6` (the same tracks falling: score 5, the worst), `nine` (9 tracks: sampled), `stored-profile` (stores
  `order_profile: arch-v1`), `empty` (no tracks).
- `golden/rising6-rise-v1.json` - `result.arc` of rising6 under rise-v1.

## MG-746 album near-duplicate guard tests

Folder: `tests/r6/autonomy/album_duplicates/`

What this is: the album near-duplicate guard tests.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

- `album_dup_guard_check.cpp` - CTest `core.r6_album_dup_guard`: frozen R6-004 songs main-01..main-04 (album ids
  one..four). Unplanted: only the pre-existing near-copy main-02/main-03 (`TUNE` and `VERSE_LINE` share an interval
  sequence) is flagged, on `LEAD` verse spans; without main-03 the album is clear with 0 flags; per-pair whole and span
  maxima are printed (the record behind the provisional thresholds). Planted: main-01 `LEAD` bars 13-20 copied into main-03 at bar 21 as one of
  the R6-018 kinds `transpose` (+3), `re_rhythm` (durations rotated, onsets re-spaced) and `inner_voice` (the line
  under a held upper note), or every pitched track of those bars transplanted unchanged; the pair (one, three) carries
  a span flag on the right spans and no other pair is flagged. Reruns are byte-identical; each album runs under 60 s.
- `album_dup_mask_check.cpp` - CTest `core.r6_album_dup_mask`: a five-note motif planted four times in main-02 and
  main-04 is masked when declared (pair clear, masked spans listed) and flagged when not; the exact mask removes only
  the occurrence's voice-line notes; a transplant holding a motif use is masked on both sides and still flagged; a
  2-note motif is not_searchable.
- `album_dup_fixture.h` - compiles a frozen song and copies bars of one song onto new tracks of another (`copy`, or
  `copy_<track>` for a transplant) with the transforms above.
- `r6_album_duplicates.cmake` - CTest `cli.r6_album_duplicates`: `midigenesis_ws studio album duplicates` (flagged
  when main-01 appears twice, clear for main-01 and main-04 with the bible motif `RIFF` masked, too_few_songs, refusals,
  byte-identical rerun; MG-3008: the branch and song version of every album track, and a completeness check that rejects
  planted alerts without versions, exempted motif uses or the status of a limit)
  and a source check that the guard files name no near-literal mechanism outside comments. Registered only when
  `midigenesis_ws` is built.
- `fixtures/album-dup.json` - `mg.album/1` album whose bible motif is main-04's `RIFF`; tracks are added by the test.

## MG-703 album motif map tests

Folder: `tests/r6/autonomy/album_motif/`

What this is: the album motif map tests.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

- `album_motif_map_check.cpp` - CTest `core.r6_album_motif_map`: frozen R6-004 main-01 with a track `plant` carrying
  the five-note test motif at bars 2 (exact), 6 (transposed +5), 10 (inverted), 14 (retrograde), 18 (re-rhythmed) and
  22 (augmented x2), and a track `inner` whose lower voice carries it under a held upper line (bar 26); main-02 as a
  second song, a planned track without a song version (not_measured) and a two-note motif (not_searchable). Every
  planted use is located by form or type, track, voice and bar; the JSON equals `golden/planted-map.json` (50 chance
  draws there).
- `album_motif_chance_check.cpp` - CTest `core.r6_album_motif_chance`: the Poisson-binomial band rule on hand-built
  rates; the frozen songs main-01..main-04 without the test motif stay within the chance band, the same songs with the
  motif planted twice each are above it (1,000 draws, seed 20261203); a song with no interval pool is not counted;
  4 songs x 2 motifs under 60 s.
- `album_motif_fixture.h` - the five-note test motif and the helpers that plant it on a new track.
- `r6_album_motif_map.cmake` - CTest `cli.r6_album_motif_map`: `midigenesis_ws studio album motif-map` (mapped with
  coverage, band and verdict, occurrences with place, no_motifs, refusals, byte-identical rerun). Registered only when
  `midigenesis_ws` is built.
- `fixtures/album-tune.json` - album whose bible motifs are main-02's `TUNE` and a two-note `TWO`;
  `fixtures/album-empty-bible.json` - album without bible motifs.
- `golden/planted-map.json` - the reviewed map of the planted album.

## MG-765 album sequencing tests (R6-101)

Folder: `tests/r6/autonomy/album_sequence/`

What this is: the album sequencing tests.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the three tests are listed
below.

Three tests, offline, 0 USD:

- `core.r6_album_sequence` (`album_sequence_check.cpp`): constructed albums whose best order is known by construction.
  The songs are short synthetic songs built in code (`album_sequence_fixture.h`): one key, one tempo, four bars, a
  scale melody plus a chord track. Cases: five songs in C, G, D, A, E (shuffled) with `dominant` declared at every step
  (best order C G D A E, 0 violations); a tempo-band chain with one feasible order; two relation-feasible orders that
  differ in seam distance; a full tie (the input order wins); profile `rise-v1` with an all-`free` plan; profile `none`
  where planned energies change nothing (SC-004); an 8-track album sequenced exhaustively in under 30 s (SC-005).
- `core.r6_album_sequence_exact_null` (`album_sequence_null_check.cpp`): the permutation baseline on the frozen R6-004
  songs (`tests/fixtures/r6/main/songs`, compiled at seed 1): 6 tracks enumerate exactly 720 orders (method
  `exhaustive`), the distribution sums to 720, both percentiles lie in [0, 100], identical on rerun; 9 tracks sample
  100,000 orders with seed 20261203 (method `sampled`), identical on rerun; 0 and 1 tracks have nothing to order.
- `cli.r6_album_sequence` (`r6_album_sequence.cmake`): `midigenesis_ws studio album sequence --json` on scratch
  projects (outcome `sequenced` with the chosen and current order, percentiles, method and curves; the album is not
  changed; `nothing_to_order`; `ws.album.none` 7, `ws.album.order_profile` 5, `ws.album.token` 2; byte-identical rerun).

Spec: `specs/765-mg-765-album-sequencing-with-relation-objectives-and-ex/`.

## MG-758 authored mock scripts (`mg.auto.mock_script/1`)

Folder: `tests/r6/autonomy/scripts/`

What this is: authored mock-provider scripts for the autonomy loop tests.

Deterministic mock-provider scripts for the autonomy loop tests (`core.r6_auto_loop_mock_scripts`,
`core.r6_auto_loop_draft_only`): good_plan, refusal, malformed_mgl, breaking_repair, regressing_repair. Each names its
expected outcome and step sequence under `expect`. The mock is a test fixture only (label `mock`, 0 USD, nothing sent);
its replies are never model results. Format: specs/758-mg-758-autonomous-production-loop-controller/contracts/autonomy-loop.md.

## Similarity representations (MG-743, R6-219)

Folder: `tests/r6/autonomy/similarity_repr/`

What this is: the checks of the three near-duplicate representations of the shared detector library.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

Checks of the three near-duplicate representations of the shared detector library
(`include/midigenesis/analysis/similarity_representations.h`, version `mg-743/1`; contract
`specs/743-mg-743-near-duplicate-representations-in-the-shared-det/contracts/similarity-representations.md`).

| Test | Program | Proves |
|---|---|---|
| `core.r6_simrepr_invariance` | `simrepr_invariance_check.cpp` | R6-018 transposed, re-rhythmed (L4), re-voiced (inner_voice) and augmented copies on the 24 frozen R6-004 songs reach resemblance 1.0 in each invariant representation and below 1.0 where the contract says; inner-voice copies are contained in the all-voices set of their host window (top-voice containment printed for contrast); interval and contour at n 6 and 3, onset at 2 bars; at least 10 known comparisons per cell |
| `core.r6_simrepr_containment` | `simrepr_containment_check.cpp` | a section transplanted into a longer host (seeded original material) has containment 1.0 in the host and, in `interval`, the host's containment in it equals its share within one n-gram (contour: below 1.0, its three-symbol n-grams repeat); section-level resemblance 1.0; diagnostics |
| `core.r6_simrepr_deterministic` | `simrepr_deterministic_check.cpp` | byte-identical reports equal to `golden/simrepr-songs.json`; the MG-270 batch diversity report equals `golden/diversity-mg270.json` (unchanged) |

Fixtures: `tests/fixtures/r6/main/songs/main-NN.mgl` (compile seed 20261203) and `tests/r6/transforms/labels/`.
Goldens hold only set sizes and ratios (no hashes). Regenerate `simrepr-songs.json` only on an intended change that
bumps the version: `mg_core_tests simrepr_deterministic_check tests/fixtures tests/r6/autonomy/similarity_repr --write`
(the MG-270 golden is never rewritten by `--write` once it exists).

## Critique check fixtures (MG-747, R6-159)

Folder: `tests/r6/critique/check/`

What this is: hand-written inputs for the critique check tests; mock data only.

Hand-written inputs for `core.r6_commentary_guard`, `cli.r6_critique_check` and `mcp.r6_critique_check`; mock data,
never a model's output.

- `facts.json`: one song in the MG-701 per-song facts shape (two metric facts, two located facts of one metric in two
  sections, two sections).
- `faithful.txt`: three statements, each backed by a fact (outcome `all_supported`).
- `planted.txt`: two supported statements, one planted contradicted number (melody.range_usage 0.80 vs 0.62), one
  invented metric (`groove sparkle`, unsupported) and one taste statement (not checkable): outcome
  `unsupported_present`. `planted.json` is the same text as `{"text": ...}`.
- `golden-check.json`: the expected `result` of `studio critique check --critique planted.txt --facts facts.json`.

Offline, 0 USD.

## MG-749 consistency fixtures

Folder: `tests/r6/critique/consistency/`

What this is: constructed fixtures for the critique consistency test.

`fixtures.json` holds constructed slice pairs with hand-derived counts of unchanged slices and flips (definition in the
file's note): identical lists, a median shift that flips an unchanged slice, a value change within and beyond the 0.005
precision, and slices that are unknown on one side or whose phrase bounds moved (never unchanged).

## MG-748 counterfactual critique fixtures

Folder: `tests/r6/critique/counterfactual/`

What this is: the frozen fault-to-metric mapping and fixtures of the counterfactual critique tests.

- `mapping.json`: the frozen fault-to-metric mapping table (fault list version 1). Its sha256 over these LF bytes is
  frozen in `src/orchestration/critique_counterfactual.cpp`; the harness refuses any other table. Changing it needs a
  new MG id and a new fault list version.
- `answer-key.json`: hand-built scoring cases for the pure pair scorer (mention, persistence, exact random-locator
  baseline, points away); each expected value was worked out by hand from the formula in the file's note.
- Fault classes (planted in memory only, never written): register_collision, off_key_notes, leap_insertion,
  density_spike, flattened_velocity, bass_non_chord_tones; sizes 2 and 8 bars.

## Critique fact matcher check (MG-741, R6-210)

Folder: `tests/r6/critique/matcher/`

What this is: the check of the critique fact matcher.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the test is named below.

`core.r6_critique_match` (`matcher_check.cpp`) checks the matcher in
`include/midigenesis/orchestration/critique_check_match.h`, which labels each MG-723 statement `supported`,
`contradicted` (number outside its stated precision, wrong direction, wrong locator), `unsupported` (unknown metric, no
matching fact) or `not_checkable`, and names the fact it used. The construct is support of atomic statements by
measured facts; it is not faithfulness to model internals and not a musical judgement.

- Planted cases cover every label and reason (bar spans inside and outside the fact's section, ordinal sections,
  rises/falls with no fact kind, integer and percent precision, advice with and without post-change facts, empty input,
  a song without facts).
- The frozen MG-701 set (R6-211) is read only through its manifest; each statement is split by MG-723 from its text
  and matched against its song's facts; construction labels are read only to score.
- `validation-report.json` is the first scored run, written once with `--write` after the planted cases passed
  (2026-12-06): 600 of 600 statements agree with their construction labels (contradicted 150/150, not_checkable
  200/200, supported 200/200, unsupported 50/50), 0 disagreements, 0 constructed contradicted or unsupported
  statements labelled supported. Every run writes its report to the build tree and must equal this file byte for
  byte; a second `--write` refuses. A later matcher change takes a new MG id and keeps this report.

Template statements are cleaner than model prose; E48 also measures the splitter on real stored critiques (MG-723).
Offline, no model call, 0 USD.

## Critique statement splitter checks (MG-723, R6-158)

Folder: `tests/r6/critique/splitter/`

What this is: the checks of the critique statement splitter.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are named below.

The splitter (`include/midigenesis/orchestration/critique_check.h`) cuts critique text into atomic statements and
records their parts (number and written precision, registry metric or unrecognised phrase, locator, direction,
hedge, cited fact ids, checkable and reason). It labels no support; the MG-741 matcher does.

- `core.r6_critique_splitter` (`splitter_check.cpp`): the frozen MG-701 set (R6-211), read only through
  `tests/r6/critique/validation_set/manifest.json` (every file hash checked; a planted mismatch and a missing file are
  refused naming the file). Every one of the 600 statements must split into exactly one statement with the recorded
  parts; each song's statements joined into one paragraph must split back into the same count and order; two runs
  must be byte-identical; the embedded alias table must equal `scripts/experiments/critique_templates.json`.
- `core.r6_critique_splitter_real_recall` (`real_recall_check.cpp`): recall on the real stored critiques of the
  MG-672 subset (`tests/r6/critique/stored/manifest.json`, n = 6 items from 2 critique texts; small n, reported as
  is). References come from the cited fact ids only, never from hand labels. The report goes to the build tree
  (`<build>/r6_critique_splitter/real-text-recall.json`); only `--write` updates a committed copy here. The recorded
  MG-642 stage files are local, gitignored evidence: where they are absent the check prints
  `skip: recorded critique sources not available (...)` and writes nothing.

Privacy: the report and logs hold item ids, hashes, model and date labels, fact ids and counts, never reply text.
Offline, no model call, 0 USD. `critique_set.h` is the manifest-checked loader shared with the MG-741 matcher check.

## Stored Round 5 critique subset (MG-672, R6-160)

Folder: `tests/r6/critique/stored/`

What this is: the frozen subset of stored earlier critiques, the stored-critique arm of experiment E48.

`manifest.json` freezes every stored Round 5 LLM critique that has the fact list it was given, selected through the
R6-220 recorded-plan corpus loader (`scripts/experiments/corpus.py`, MG-664), the single reader of recorded LLM data.
It is the stored-critique arm of experiment E48 (R6-164): descriptive only, never tested against a threshold.

- **Items (n = 6, from 2 critique texts, one MG-642 campaign):** the three findings of MG-642 stage S5a (first
  critique, `recorded qwen/qwen3.8-27b 2026-12-03`) and the three changes of stage S5b (final critique as an MGL diff,
  `recorded claude-opus-5-5 2026-12-03`). Both were given the eight S4 guard facts F1..F8 (S4 order). The small n is
  reported as is, never padded or synthesised.
- **Per item:** census row (loader record id and source id), source path and sha256, pointer into the source, item
  sha256 (canonical JSON of the pointed finding or change), the full fact list with its source path and sha256, the
  cited fact ids and any cited id missing from the fact list, the `recorded <model> <date>` label and a redaction note.
- **Not selected (listed with reasons):** the other 12 MG-642 stages (plans, offline stages, judge verdicts, refused
  and unusable stages) and the 13 other census sources (MG-286 cells and calls, MG-375 calls and result summaries,
  the MG-201 session, run metadata): none stores a critique text with its fact list.
- **Privacy:** no reply text, prompt text, request id, idempotency key or credential is copied, and no hand label is
  added. Only the offline guard facts are copied. 0 USD, no provider call.

### Reading an item (E48)

```python
import stored_subset as S, corpus as L      # tests/r6/corpus/critique_stored, scripts/experiments on sys.path
corpus = L.load()
for item in json.load(open("tests/r6/critique/stored/manifest.json"))["items"]:
    finding = S.item_object(item, corpus)    # read from the loader-given path, both hashes verified
```

### Regenerate and check

`python -I tests/r6/corpus/critique_stored/stored_subset.py check` (exit 0 equal; 1 differs or invalid; 2 refused);
`write` regenerates the manifest. CTest: `governance.r6_critique_stored_corpus`. The manifest is frozen for E48's
registration; a change of the selection is a new MG id, not an edit in place.

## E32 (MG-792, R6-105): pre-build divergence note

Folder: `tests/r6/e32/`

What this is: a note on experiment E32 before its run of record.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the E32 research test runs on a
simulated studio command line only.

`research.r6_e32` drives `scripts/experiments/e32/analysis.py` on a simulated studio CLI only. The run of record has
not happened and waits for:

- MG-768 (`studio auto album`) and MG-769 (evidence build freeze);
- the studio route items the analysis checks before any call (missing on main 2026-12-06; see
  specs/792-mg-792-e32-near-duplicate-guard-calibration-and-album-d/plan.md, Studio route):
  `lab plant` with the copy types `exact` and `section_transplant` (and the transform enum in its catalog),
  `album add-track --song` (a planted composition as an album track), `auto album --guard off|on`;
  chore C57 (2026-12-08) adds these three routes: `lab plant` lists `transform` as an enum and plants `exact` and
  `section_transplant` (src/analysis/transform_suite_copies.cpp), `album add-track --song FILE` takes the .mgproj that
  `lab plant --out` writes (an MGL `--song` is compiled at the lab default seed 20261203), and `auto album --guard
  off|on` switches the MG-746 guard in the album loop (absent = on, as before);
- the frozen fixtures `tests/fixtures/r6/album-reuse/pairs.json` (intended-reuse and unrelated pairs per fold) and
  `tests/fixtures/r6/album-briefs/*.json` (E31 arm-A album briefs).

Until then a run ends `not_run: route_missing: ...` with every missing item named (spec FR-002), never a partial result.

## MG-835 (R6-259) test-suite honesty and end-user failure paths

Folder: `tests/r6/end_user_paths/`

What this is: the test-suite honesty checks and end-user failure path tests.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; each check is judged by its
exit code.

Closes RP-178 F7-01, F7-02 and lead L7-04 (docs/lab/eng-support/bug-audit/area-7-coverage.md). Tests and one repository
check only; no product change. Every check here is judged by its exit code (no pass pattern).

| File | Test | What it holds |
|---|---|---|
| expect_exit.cmake | (included by exit_codes.cmake) | `mg_expect_exit`: exact exit code plus the `error:` or `usage:` line |
| exit_codes.cmake | the nine CLI error-path tests (`-DCASE=<name>`) and cli.r6_exit_codes_exact (all nine plus a planted wrong code that must fail) | the case table: command, code, message |
| test_honesty.cmake | governance.r6_test_honesty | every pass-pattern test of the configured suite has a reason in honesty-reasons.json (`mg_repo_check test-honesty`), plus a planted unlisted test |
| honesty-reasons.json | governance.r6_test_honesty | why each pass-pattern test may ignore its exit code, by program key or test-name pattern |
| test_end_user_failure_paths.cpp | gui.r6_end_user_failure_paths | approve then Edit > Undo in the window (W7-20); AI Vary from the window opens the preview only (W7-44) |
| end_user_cli.cmake | cli.r6_end_user_failure_paths | SMF edge files give their named import warning; read-only workspace commands on an empty folder refuse with exit 3 and leave it empty |
| edge/*.mid | cli.r6_end_user_failure_paths | hand-written SMF type 1 files, 96 ticks per quarter, one track each: `sysex.mid` (one SysEx), `lyric_meta.mid` (lyric meta 0x05), `unmatched_note_off.mid`, `dangling_note_on.mid`, `zero_tempo.mid` (tempo 0) |

Planted defects are made only by the harness: `-DPLANT_CODE=` (expect_exit), `-DPLANT=<case>` (end_user_cli),
`MG_R6_PLANT=no_undo|no_dialog` (GUI test), an added test in a copy of the CTest list (honesty). The runs are recorded in
.autonomy/evidence/MG-835/planted-defects.md.

## MG-841 gate workflow fixtures

Folder: `tests/r6/gate_workflow/fixtures/`

What this is: gate workflow fixtures: a real gate manifest and its default step commands, kept byte for byte.

- `run-gates-ps1-gate-manifest.json`: byte copy of `.autonomy/evidence/MG-663/20261204T175918Z/manifest.json`, a real
  batch-gate manifest written by `scripts/run-gates.ps1` (worktree mode, the six owner steps, an existing Release build
  cache, UTF-8 with BOM and CRLF). `governance.r6_gate_workflow_manifest_equal` compares the key order of a
  `cmake/gate.cmake` manifest with it (shape mode: each step object reduced to one marker).
- `default-step-commands.txt`: the six `command` strings of that manifest, one `<step>: <command>` line each; the
  new runner must record the same strings for the default steps (with CMAKE_BUILD_PARALLEL_LEVEL unset). Since the owner's
  rerun-once rule (2026-12-04) both runners add `--repeat until-pass:2` to the two ctest steps, so those two lines carry it.
  Since MG-1201 (owner 2026-12-11) the core-test-release line also carries the core filter, which keeps the core,
  unit, regression, policy and perf tests plus `cli.version` and `cli.reproduce` (its exact text is in
  `default-step-commands.txt`); the other lines are unchanged.

Both are kept byte-exact (`.gitattributes`: `-text`).

## MGL version corpus (MG-727, R6-171)

Folder: `tests/r6/mgl/versions/`

What this is: the frozen corpus of MGL plans behind the MGL versioning contract.

This is the frozen corpus behind the [MGL versioning contract](../docs/mgl/grammar/versioning.md).

- `docs/` holds byte-exact copies of MGL plans (text and JSON). Each one comes from the repository history at the
  commit that introduced its schema revision, or from the R6-004 songs, or from round-1 legacy plans, or is a short
  example plan or future-version document. `manifest.json` records each copy's source commit and path.
- `manifest.json` lists every document with its file SHA-256 and expected outcome. It also holds the grammar revision
  records.
- `grammar/` holds the frozen grammar copy of each grammar revision.
- `version_checks.h` and `version_corpus.cpp` make up the Qt-free program `r6_mgl_versions` (mg_core only). It runs
  the tests `core.r6_mgl_version_corpus` and `core.r6_mgl_migration_registry`. Its `record` mode rewrites the
  expected outcomes after an intended change (see the contract's update procedure). No test runs `record`.

All files under `docs/` and `grammar/`, plus `manifest.json`, are stored without line-ending conversion
(`.gitattributes`). All plans are original MidiGenesis material (MIT), with no copied music.

## Planted-transform set (MG-675, R6-018)

Folder: `tests/r6/transforms/`

What this is: the golden planted-transform set of the one planting library.

Golden planted set of the one planting library of Round 6 (`include/midigenesis/analysis/transform_suite.h`,
`src/analysis/transform_suite.cpp`): for each of the 24 frozen R6-004 songs (`tests/fixtures/r6/main/songs`, compiled
with seed 20261203, LLM-written plans per the MG-659 fixture README), the 7 transforms x 4 size levels with the frozen
seeds of `tests/fixtures/r6/main/planted-transform-seeds.json` (all levels of one song and transform share its seed).

- `labels/main-NN.json`: schema `midigenesis.r6.planted_set.v1`; `plantings` holds 28 entries in seed-list transform
  order and levels 1..4, each a label document (`midigenesis.r6.planted_labels.v1`) or a refusal with its error code.
- Field reference, units and the frozen parameter grid (the E04 grid):
  `specs/675-mg-675-planted-transform-suite/contracts/planted-labels.md` (JSON Schema beside it).
- Labels come from construction only; no detector or metric is called. The output songs are not stored: each label
  pins its output by `output_sha256` and the library regenerates it byte for byte.

CTest `core.r6_transform_suite` regenerates the whole set, checks byte-identical reruns, verifies every label against
its notes and compares with these files. After an intended change of the grid or algorithm, bump
`kTransformSuiteVersion` and regenerate:

```text
<build>/Release/mg_core_tests.exe r6_transform_suite_check tests/fixtures tests/r6/transforms/labels --write
```

Add `--midi-out <dir>` to also write every planted song as a Standard MIDI File (for experiment runs; not committed).
