# Is "needs engineering" still true? Part d (2026-12-23)

Eight items of the research ledger say that something is missing in the program: metric cards, evidence records, the overlap
screen, albums, tests, number formats and the discovery lab. All eight still have a real gap on main c5a5429958. None needs a
new number: open ids exist for all. But twelve of these ids leave out a point, so there is one sentence to add for each.

Everything here is **read**, not run: code of main c5a5429958, the engineering ledger copy of 09:11 EST and the list of
reserved ids. Work files: `C:/GIT/MidiGenesis-tmp/research-r/runs108/`.

## Verdicts

| Item | What the person cannot do or is not told | Verdict | Open ids |
|---|---|---|---|
| RP-361 | That a metric is easy to raise without better music, and that no listener test backs it | waits | MG-4010, MG-3976 |
| RP-364 | The limits we proved by hand; the cards say "none recorded" | part finished | MG-3976, MG-1105, MG-2041, MG-4367 |
| RP-481 | On which system and processor a recorded run was made | part finished | MG-1912, MG-2108 |
| RP-611 | That a "clear" result searched the top line only; that a reference was read on an assumed time grid | part finished | MG-4007, MG-4008, MG-4009, MG-4213, MG-1553, MG-1808, MG-2155, MG-1721, MG-2634 |
| RP-613 | Whether each song keeps the album's chord sequence; two palette checks can disagree | part finished | MG-4011, MG-1988, MG-4006, MG-2270, MG-3880, MG-1235, MG-788 |
| RP-672 | (Developers) whether the theory oracle's tests would notice a lost rule exception | part finished | MG-1910 |
| RP-720 | That "92.5 BPM" may be read as 92 on a system with a decimal comma | part finished | MG-4012, MG-1979 |
| RP-770 | How many of the tried seeds reach the targets, per strategy | part finished | MG-3981, MG-2401 |

Count: waits 1, part finished 7, finished 0, new id 0. "Not worth building" applies to two parts (RP-364, RP-672).

## Sentences for ids that are already open

| Id | Gap in its text | Sentence to add, with planted fault |
|---|---|---|
| MG-4010 (RP-361) | Covers gaming only. Its "none known" would also cover three metrics that the study calls "resistant" although the search never moved them (gain exactly 0.0: `harmony.cadence_coverage`, `longform.final_resolution`, `longform.energy_arc_fit`) | Each card also says "compared with listeners: untested"; a metric that the search never moved reads "not moved by the search", not "none known"; `stepwise_ratio` and `role_separation`, which are on the list but not in the study, name their source or say "not checked" [planted: `final_resolution` shown as "none known"] |
| MG-3976 (RP-364) | Says what a value rests on, not the limits proved by hand | The failure text of `rhythm.meter_coherence` says that in 6/8 every eighth counts as on the beat; that of `harmony.cadence_strength` and `longform.final_resolution`, both versions, says that a C minor chord counts as the end of a C major song [planted: "none recorded" left on `meter_coherence`] |
| MG-1912 AC-3 (RP-481) | Asks for the compiler, which the run manifest already has | The run manifest also names system and version, processor and C runtime, "unknown" when unreadable, and no computer name; two runs that differ only there still compare equal [planted: an unreadable runtime left out without a word] |
| MG-1553 AC-1 (RP-611) | Does not say on which route | The parts not searched are named on every route: command, MCP, export bundle and window [planted: the command alone keeps a bare "clear"] |
| MG-1808 AC-1 (RP-611) | "Same result on three routes" will contradict MG-4008, which starts the window on all tracks while command and MCP stay on the top line | Same result for the same mode; without a mode each route names the one it used [planted: a route that does not name its mode] |
| MG-2634 AC-5 (RP-611) | The planted pairs have no copy moved between major and minor and no common cadence. The spec on `feat/spec-ahead-10` adds intervals only | Add both kinds and give hits per kind; the old counts stay beside the new ones [planted: the shared cadence labelled as a copy] |
| MG-4011 (RP-613) | A song without chord symbols is "fail" today, as if it lacked the sequence. The check reads the song's chord list, not its notes | A song without chords is "not measured", and the report says that it read the chord list [planted: an imported song without chords named as lacking the sequence] |
| MG-1988 AC-2 (RP-613) | Two rules exist for a part with a foreign instrument | `album check`, the album findings and the automatic loop use one rule: a part without notes does not count, percussion parts are left out [planted: a silent foreign part that fails in one of the three] |
| MG-1910 AC-1 (RP-672) | A check of the document. It does not run the mutations, and "defect class" is open | Each mutation is a test row that must fail; for the theory oracle these include the ten in its protocol that have no row (listed below) [planted: a mutation that changes nothing is reported as "not caught"] |
| MG-4012 (RP-720) | Linux only, and a skip when no such locale is installed | The same test runs on macOS, and one fixed plan gives the same MIDI hash under both settings; if every system skips, that is reported as not run [planted: the call removed; the tempo reads 92] |
| MG-3981 (RP-770) | Counts candidates per target, not seeds per strategy | For each strategy and parameter set the report says how many of the tried seeds are inside all targets. Seeds with equal notes are listed once (`src/generators/discovery_lab.cpp:422-433`), so 3 of 3 could be counted as 1 of 1 [planted: only listed candidates counted] |
| MG-2401 AC-3 (RP-770) | One row per identical output, but not what the row shows | The row lists all its seeds and parameter sets, also when two strategies give the same notes [planted: two strategies with equal notes on two ranks] |

## Evidence per item

**RP-361.** `MetricCard` has no field for gaming or listeners (`include/midigenesis/analysis/metric_registry.h:59-66`). The card of
`melody.leap_recovery` says "checked" (`src/analysis/metric_registry.cpp`, table `cardOverrides`), while
`src/analysis/range_profile.cpp:300-312` shuts the metric out as "known gameable". The study
(`tests/regression/benchmarks/validity-study.json`) has eight metrics: two gameable, two inflatable, four "resistant", of which
three gained exactly 0.0. It also records that no human rating exists. MG-2610 AC-1 asks for the listener study itself; that is a
measurement, not a card.

**RP-364.** Each named defect:

| Defect | Today | Id |
|---|---|---|
| Key profile values | Three libraries agree; that the first printed table was not read is stated (`tests/oracles/theory/PROTOCOL.md`) | done, MG-1049 |
| Accent alignment and velocity | The card states the limit, with the 6/8 case | done, MG-1058 |
| Planned energy lost in plain MIDI; 0.5 for a flat plan | Card says "none recorded" | MG-1105, MG-4367 |
| Estimator accuracy | No field | MG-3976 |
| Beat in 6/8 | `src/analysis/analysis.cpp:280, 419-422`: the beat is one eighth, so a steady line of eighths gives 1.0; card says "none recorded" | sentence above; MG-2078 AC-3 changes the bar, not this |
| Cadence strength reads chords only | MG-3976 will mark it "declared plan"; MG-2041 AC-2 makes a value from the notes | open |
| Cadence strength and final resolution ignore the mode | Not on any card; no id found | sentence above |
| Copied neighbour played backwards | The continuity measures were never built, so there is no card to correct | not worth building |

**RP-481.** Finished: missing DAW evidence gives NOT RUN and exit 77 (`tools/repo_check/checks/daw_reports.cpp:824-825`); the rules
are read by commit and hash (`tools/evidence/reproduce_track.h`, MG-1115); compiler and build type are in the run manifest
(`tools/evidence/run.cpp:549-551`). The old reason is half out of date: evidence *bundles* do name the C runtime
(`tools/evidence/bundle.cpp:244-256, 570`), as the paper says (`manuscript.md:491`). Run manifests do not (`run.cpp:169-215`), and
neither names system or processor. Helpers for processor and runtime exist (`include/midigenesis/core/platform.h:61, 343-346`).
MG-1747 is for the freeze record and is parked. Diagnostics: the model comparison keeps up to 20 per turn and the full count
(`src/evolution/comparative_benchmark.cpp:320-336, 610-611`); keeping every turn of a failed cell is MG-2108 AC-3.

**RP-611.** Finished: counts of misses and false hits (`src/analysis/originality_error_rates.cpp:14-21`: top line misses 100 of
160, all tracks together 20 of 160; false hits 10 and 9 of 100), tested on 13 kinds of pair; the rule for a short exact quote;
threshold, detector, references and places in the report. Open: MCP has no mode and builds references without a grid
(`src/mcp/tools/inspection_tools.cpp:461-500`); 480 is assumed (`src/analysis/originality_screen.cpp:131`); the bundle always uses the
top line (`src/export/package.cpp:1603-1608`); the window says "clear" without naming what was not searched
(`src/gui/originality_panel.cpp:50`). The name "reference-overlap" waits for MG-1721 and MG-2155. The command stays on the top line
by default. I found no id that changes that; naming the mode is enough. Small: `docs/cli/README.md:3521` does not list `--mode`.

**RP-613.** Finished: palette, order against shuffled orders, and duplicates run on real songs. The chord sequence check exists
and is used by the automatic loop only (`src/composer/autonomous_album.cpp:228`); `studio album check` has no such block
(`src/cli/studio/studio_album_export.cpp`, `cmdAlbumCheck`). A song without chords stays "fail"
(`src/composer/album_metrics.cpp`, `checkAlbumConstraints`: the outcome starts as "fail" when a song exists). The palette check there
counts parts without notes (`:742`), while `paletteJson` in the command skips them; percussion by role is treated differently
too. Named renderer: only for values measured from sound (MG-1994). The two shared-bible studies wait for MG-1235 and MG-788.

**RP-672.** Finished: the three MIDI refusals (`tests/core_standalone/song_open_check.cpp:231-236, 579-581`) and the Enter key
(MG-3525, passed). The count validator belonged to a file that is gone: not worth building. Mutations: the protocol of the theory
reference names eleven checks made by hand (`theory-reference-protocol.md:190-193`). `tests/oracles/theory/contract/cases.txt` has a
row for one of them (reversed profile rotation) and for three others. Ten have none: octave shift, step exemption, run length,
inner-voice exception, its inner-only condition, leading-tone pitch class, spacing bound, closed window end, the note taken at
the end of the span, tie tolerance. `rp-loop-r.md` named only four. The contract also has no case for leading tones or sevenths, so
those mutations need a case first.

**RP-720.** Finished: one table of notes for all generators and three songs must match on every system
(`tests/core_standalone/note_table_check.cpp`, MG-3786, passed). Open: no `setlocale` call in `src` or `include`; the tempo is read with
`strtod` and `stod` (`src/composer/brief.cpp:297`, `src/cli_ws/ws_cli.cpp:2071, 2098`). The wrong tempo itself was never seen; MG-4012
starts by checking it. Line endings: MG-1979, partly built on `feat/r7-g051-mgl`, not merged.

**RP-770.** Finished: equal notes from other seeds are listed once with their seeds; parameters without effect and
strategies that ignore the seed are named (`src/generators/discovery_lab.cpp:422-433, 485-521, 818-824`). Open: equal notes from
other parameters keep their own ranks (MG-2401), and seeds inside the targets are not counted.

## Method check: the opposite argued for three items

Drawn with seed 1224: RP-364, RP-770, RP-672.

| Item | The opposite, argued | What changed |
|---|---|---|
| RP-364 | "MG-3976 covers it." True for "reads the chord list only", which becomes "declared plan". Not for 6/8 and not for the mode | The sentence was cut to these two limits |
| RP-770 | "Finished: duplicates are caught." True for seeds, false for parameters | Verdict stays; the counting trap was found here |
| RP-672 | "Finished: `oracle.theory_parity` compares the oracle with the reference on 573 passages, so a lost exception would show." Likely, but no recorded test proves it | Verdict stays, priority low |

## Outcome lines for the ledger

- RP-361: waits for MG-4010 (with the listener line) and MG-3976; the listener study itself is MG-2610 AC-1
- RP-364: part finished (key profile, accent alignment); waits for MG-3976 (with 6/8 and mode), MG-1105, MG-4367, MG-2041
- RP-481: part finished (NOT RUN, pinned rules, compiler; bundles name the C runtime); waits for MG-1912 (system, processor, runtime) and MG-2108
- RP-611: part finished (error counts, short-quote rule, report fields); waits for MG-4007, 4008, 4009, 4213, 1553, 1808, 2155, 1721, 2634
- RP-613: part finished (palette, order, duplicates); waits for MG-4011, MG-1988 (one palette rule), MG-4006, MG-2270, MG-3880, then MG-1235 and MG-788
- RP-672: part finished (MG-3525); mutations wait for MG-1910, low priority; count validator not worth building
- RP-720: part finished (MG-3786); waits for MG-4012 and MG-1979
- RP-770: part finished (equal seeds listed once); waits for MG-3981 (seeds per strategy) and MG-2401

## Not checked

- No build, test or command was run. "Passed" is the state in the engineering ledger.
- Branches: only commit subjects that name one of these ids were searched. A branch without the id in its subject could be missed.
- Whether Qt changes the number format on macOS as it does on Linux.
- Whether `oracle.theory_parity` really fails for each of the ten mutations.
- The longer "findings" lists were read, but not judged one by one.
- One search over `src` and `include` ran before three file names with closed words were filtered out. It printed nothing, and I did
  not go back to them. Three listings of code folders were also unfiltered.

## Second reading (research lead, 2026-12-23)

Read again on main c5a5429958, and right: the metric card has no field for gaming or listeners; the list of gameable metrics in
`range_profile.cpp`; the beat rule in `analysis.cpp`; equal notes of other seeds listed once; the bundle's fixed top-line screen; the
"fail" for a song without chords (`album_metrics.cpp:748`); no `setlocale` call in `src` or `include`. One correction to RP-611: the
window does name the mode it used, under the outcome (`src/gui/originality_panel.cpp:52`). It does not say which parts were not searched.
Not read again: the ten mutations, the evidence manifests and MG-2634's branch.
