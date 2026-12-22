# Research items, group H: plan language, conversions, failed plans, role tools, coordination between parts

Code read: origin/main at 39b9708eaf. Everything below is by reading; no program or test was run.
One line per item is in `rp-loop-h.tsv`.

| Result | Count | Items |
|---|---|---|
| met | 2 | RP-477, RP-667 |
| covered by open MG ids | 3 | RP-731, RP-736, RP-750 |
| duplicate | 3 | RP-578 (of RP-505), RP-707 and RP-732 (of RP-336) |
| needs a run | 2 | RP-505, RP-604 |
| needs engineering | 4 | RP-448, RP-553, RP-577, RP-665 |

Three "covered" items need more than one MG id. They close only when all the ids named in the table are done.

## Real gaps

1. **A refined song cannot be committed over MCP** (RP-448). `evolve.refine_keep` keeps the best song in the session only
   (`src/mcp/tools/evolution_tools.cpp:948`). Neither `workspace.revise_song` nor `song.propose` accepts it.
2. **A plan inside a JSON code fence counts as a failed plan** (RP-553). `src/evolution/comparative_benchmark.cpp:527-543`
   returns an empty plan for it. That blames the model for a wrapping fault.
3. **Stored MIDI hashes lack the export version** (RP-665). See `src/orchestration/factory_post.cpp:496`,
   `src/evolution/comparative_benchmark.cpp:860` and `src/cli/main.cpp:2852`.
4. **The hard and soft rule report has no user** (RP-577). MG-2128 is recorded pass, but only its test calls
   `renderRuleReport` (`src/generators/engine_rules.cpp:87`).
5. **The grammar option has no user** (RP-336, RP-732). Only a mock test calls `applyGrammarOption`
   (`src/ai/provider/grammar_decoding.cpp:42`), and the local request never sends a grammar (`src/qt/llm.cpp:550`).
   MG-1254 (pending) asks for a mock backend only, so finishing it does not make the RP-336 study possible. An earlier
   reading (`specs/rp-241-*/status.md`) found that constrained decoding could have prevented at most 4 of 46 failed plans,
   or 7 with names included. The value is low, so I propose no task.
6. **Revision still scores with gameable metrics** (RP-736). Four of the six metrics in
   `src/evolution/critic_guided.cpp:291` are on the gameable list in `src/analysis/range_profile.cpp:300`. MG-2016 AC-3
   (pending) owns this.

## Engineering tasks without an MG id

**Task 1, RP-448.** Let `song.propose` and `workspace.revise_song` accept the `candidate_id` of a session candidate
instead of score text. The candidate keeps the revision it started from, and the usual lock and stale checks apply.
Files: `src/mcp/tools/song_workspace_tools.cpp:120`, `src/mcp/tools/workspace_tools.cpp:387`.
Test: refine and keep, propose by id, commit; the committed notes equal the candidate's notes.
Planted failures: a stale starting revision and a changed locked note are both refused, and nothing is stored.

**Task 2, RP-553.** Make the plan reader return the plan and what it removed: `none`, `fence`, `prose` or `both`. It must
also read a JSON plan inside a fence. Store the value in each turn record and count it per model, apart from plan errors.
File: `src/evolution/comparative_benchmark.cpp:527-543` and `:603`. Recorded cells are not changed.
Test: one valid plan sent bare, fenced and with prose gives the same plan and three different wrapping values.
Planted failure: a fenced JSON plan recorded as a failed plan must fail the test.

**Task 3, RP-665.** Write the export version beside every new `midi_sha256` in the factory record, the benchmark cell and
the chart preflight report. A comparison of two different versions must say `different_export_version`, not `drift`.
Old records without the field read as `unknown`.
Test: the same song written with versions 1 and 3 gives `different_export_version`.
Planted failure: a record without the field that is reported as `match` or `drift` must fail the test.
A second test should compare a replay against a planted engine change, because today's planted mismatch is only another seed.

**Task 4, RP-577.** Show the MG-2128 rule report in the CLI and MCP description of a generation engine: each rule, hard or
soft, guaranteed or not, with its violation count and rate.
Test: the output lists every rule of one engine with known counts.
Planted failures: a rule without a label and a rule without a count must each fail the test.

## Run protocols (offline, no model calls)

Both runs describe the notes and make no quality claim. Copy the released programs out first, and record their SHA-256.
Stop and report if a needed value is unknown in more than 10% of the songs. The intervals use 10,000 bootstrap draws of
whole plans or whole songs, seed 20261222.

**Protocol 1, RP-505: do register limits separate the parts?**
- Input: the 24 plans in `tests/fixtures/r6/main/songs`. Arm A is the plan as written. Arm B is a copy with every
  `REGISTER low..high` clause removed. Every plan has at least one such clause.
- Command, once per plan and arm (48 commands):
  `midigenesis_ws studio analyze --all --mgl PLAN --seeds 1,2,3 --json`
- Read the mean over the seeds of `arrangement.register_collisions` (main) and `texture.pitch_range_overlap` (second).
- Pass rule: the 95% interval of the mean difference B minus A for the main metric is above 0. Report any other result as
  "no measured effect" or "opposite effect". List every arm B plan that is refused and leave out its pair.
- Control: give all pitched parts of one plan the same register. Its pitch range overlap must rise.
- Do not use `midigenesis mgl registers` for this. It keeps a layout only when collisions fall, so its gain is built in.

**Protocol 2, RP-604: does the kick-guided bass follow the kick more than chance?**
- Input: presets house, funk, rock and progressive_trance, seeds 1 to 20, with and without `--kick-bass` (160 songs).
- Commands: `midigenesis generate --preset P --seed N [--kick-bass] --out X.mid --project X.mgproj`, then
  `midigenesis_ws studio analyze --all --input X.mgproj --json`
- Read `groove.kick_bass_alignment` under `result.groove_baseline.descriptors`: its value minus the shuffled mean
  (200 shuffles, seed 20261212 by default).
- Pass rule: the 95% interval of the paired difference, guided minus unguided, is above 0. Report each preset too.
- Limits to state: the guided route turns off bass timing humanizing (`src/generators/song.cpp:1239`), so this is not a
  test of humanizing. There is no real-music arm. Bass that interlocks with the kick scores low here by definition, so a
  low value is not a fault.

## What I did not check

- I ran no test. "Met" means that the test exists and asserts the planted case.
- I did not confirm that every plan still compiles without its `REGISTER` clauses. Protocol 1 lists the refusals.
- I did not check whether the generator browser plays a preview alone or with the other parts (a side remark in RP-750).
- I did not reread the manuscripts for this group and found no wrong statement in the few lines I compared.
- The search tools used a filtered copy of the code. A caller in a script or in Qt interface files outside `src/` and
  `tests/` would not show up in "has no caller".
