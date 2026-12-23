# Which open research items are finished by now? (2026-12-23)

Group R76. No product program was run. It follows [covered-items-1222.md](covered-items-1222.md), which looked at the
"covered" items at main e3683f3b42.

## Plan (written before the results, 2026-12-23 04:47 EST)

Inputs: `docs/lab/paper/ledger.json` at 11da86a69b, and `.autonomy/ledger.json` and the code on main at c5a5429958.

1. **Items.** Every pending item whose outcome starts with "covered:" or "needs-engineering:".
2. **Ids.** The script collects engineering ids from four places: the outcome, the row of the item in the `rp-loop-*.tsv` and
   `covered-items-1222.tsv` tables, lines of the item's evidence pages that name the item, and engineering features whose text names
   the item. Each id gets its state on main now, with the last gate that is recorded.
3. **Sorting by state only.** *All passed*, *waiting* (open ids named) or *no id*. State alone closes nothing.
4. **Reading.** An item is a candidate to close only if each part of its own acceptance text has a passed id or a finished page, and
   the code or test was read on main and is reached by a window, a command or an MCP tool. A test alone is not enough.
   A part without passed work keeps the item open, and the part is named.
5. **Lost tasks.** A part that no id asks for becomes one line: what, where, a test. Before "no id exists" is written, main's ledger
   is searched for the subject with at least two different words.
6. **Planted cases for the script:** an item with one pending id, an item with an unknown id, an item with no id, and an item with
   only passed ids. Each must land in its own group.

Nothing is closed here. The lead decides.

## Results in short

- **Finished by the ledger's state alone: 3 of 174 items.** One of them (RP-672) is not finished. One (RP-202) is parked by the
  owner. Only RP-432 is really a candidate to close by that route.
- **Reading found four more candidates** (RP-730, RP-577, RP-516, RP-470). Each still names an open id, but that id asks for more
  than the item's acceptance text.
- **There are not 25 items that qualify.** The code of main was read for 23 items. For 77 more covered items the acceptance was
  compared with the reason written on 22 December and the state of the named ids. The rest is "state only".
- **Five passed features are reached by nothing in the product.** Their code is called only by their own tests, and no open id asks
  for the missing step (table "Passed, but reached by nobody").
- **23 parts have no owner**: 17 need a new line, 6 need one sentence more in an open id.

How each statement is known: *run* = the scripts beside this page, planted cases passed. *Read* = code, tests and specs of main
c5a5429958. No test, build or product command was run, so "met" means "the code and a registered test for it were read".

## Counts (run)

| Group by state only | covered | needs-engineering | Sum |
|---|---:|---:|---:|
| all named ids passed | 1 | 2 | 3 |
| waiting for an open id | 109 | 60 | 169 |
| no id at all | 2 | 0 | 2 |
| Sum | 112 | 62 | 174 |

- The two without an id (RP-196, RP-306) are parked by the owner. 19 covered items are parked in total.
- The 169 waiting items name 326 different open ids. All ids of every item are in
  [rp-open-items-1223/ids.tsv](rp-open-items-1223/ids.tsv).
- 106 engineering features passed since the reading of 22 December (main e3683f3b42). 19 items name one of them. Each of the 19
  still names an open id as well.
- Limit of the script: it lists every id near an item. An id can be named there without being needed. So "waiting" is too high
  rather than too low, and RP-730, RP-577, RP-516 and RP-470 are examples of that.

## Candidates to close (read, not run)

| Item | Why its own acceptance is met | Reached by | What to know before closing |
|---|---|---|---|
| RP-432 | Album saved as a revision, checked, duplicates over all 6 pairs, exported; order compared with all orders | `studio album auto`, `check`, `duplicates`, `sequence` | Two fixtures show it, not one. Signature view is MG-4011, stop at a locked song is MG-3989; neither is in the acceptance |
| RP-730 | Late or early humanised starts at a seam are counted (MG-1983, passed, named by no table) | `studio album seam-window` | Album command only. The frozen seam measures still read raw starts |
| RP-577 | Asks only for an id or a decision per gap; the last gap now has MG-3971 | ledger text | Closing says "every gap has an owner", not "every gap is built" |
| RP-516 | One part, alternatives, more than one control, A/B with the original, candidate list | `studio part add`; studio window | Infill limits have no route (lost task 3), but the acceptance does not ask for them |
| RP-470 | `result.json` carries the count, the false flag and the fallback | research runner only | A person using the studio does not see it: MG-4002, open |

Places read:

- RP-432: `src/composer/autonomous_album.cpp:271-273,530-531`, `src/cli/studio/studio_album_sequence.cpp`, test
  `cli.auto_album_saves_album`, `tests/cli/r6_studio_analyze.cmake:224-231`.
- RP-730: `src/cli/studio/studio_album_seam_window.cpp`, `include/midigenesis/analysis/seam_onset_window.h` (default 20 ticks, the
  humaniser's largest shift), test `cli.studio.album_seam_onset_window` with a planted start 12 ticks early. Fallback note:
  `src/mgl/compiler.cpp:804-810`.
- RP-516: `src/cli/studio/studio_part.cpp:208,213`, `src/gui/context_action_dialog.cpp:84-92`,
  `src/gui/ab_audition_controller.cpp:329`, `src/gui/compare_dock.cpp:61`.
- RP-470: `tests/tools/real_validation.cpp:7632-7662,7743`, tests `core.role_fallback_outcomes` and
  `tests/qt/test_real_validation_role_outcomes.cpp:83,120`.

**A ruling is needed for two more.**

- **RP-469** (one last turn without tools). Built, tested, and switched on in the studio's role route
  (`src/mcp/studio/studio_roles.cpp:234`). Its tests use limits 1 and 4; the acceptance says 2. The check with a real provider is
  MG-3516 and costs money. Is the acceptance a fixture test or a paid check?
- **RP-468** (own limit and one continuation for the plan call). Met in the research runner
  (`tests/tools/real_validation.cpp:7176-7182,7405-7412`). In the studio the continuation stays off and nothing switches it on
  (`include/midigenesis/orchestration/llm_song_plan.h:431`). Is the runner enough?

## Not finished, although the state looks good (read)

| Item | What the state suggests | What is still open |
|---|---|---|
| RP-672 | All its ids passed | Two of four parts. The theory check program cannot plant a fault in a rule exception (`tests/oracles/theory/main.cpp:81-88`) |
| RP-740 | MG-3529 passed | Only one guide was corrected. `docs/guides/ai-composer.md:942-945` still describes a fallback that nobody calls |
| RP-598 | MG-2788 and MG-2519 passed | No command makes only the missing sections. MG-2519's code is called by nobody |
| RP-507 | MG-1240 and MG-3055 passed | MG-1240 works in the window. MG-3055's check is called by nobody |
| RP-524 | MG-1247 passed | The studio window cannot write the "made with AI" mark; only `studio export` does. Re-export is MG-4000 |
| RP-575 | MG-1263 passed | ENERGY with DENSITY was not measured together; MG-2746 is open |
| RP-573 | Table of 22 December: tolerance has no id | Outdated: MG-1983 passed. Only rests in the singing-range measure remain (MG-3027) |

Also read and still waiting: RP-358 (MG-1891, MG-2068), RP-580 and RP-750 (MG-1994, MG-2068), RP-593 (MG-3996), RP-612 (MG-3059,
MG-2525), RP-635 (MG-1366, MG-2871, MG-1779, MG-2237), RP-682 (MG-1886), RP-697 (MG-2759), RP-728 (MG-1884, MG-1885, MG-2637), RP-731 (MG-1980,
MG-2105, MG-2111; its fixable-errors part is met by MG-1961, whose offer to the person is MG-4245) and RP-734. For these eleven
only the ledger text was compared, except RP-593, where the code was read.

For the other covered items the ids that hold the last open part were looked up again. All are still pending, for example MG-2020
(RP-510), MG-1966 (RP-652), MG-2733 (RP-656), MG-2031 (RP-574), MG-2016 (RP-736) and MG-1588 (RP-724). **RP-398 and RP-400 wait
for no id:** their missing part is one recorded run of their fixtures.

## Passed, but reached by nobody (read; script `unreached.py`)

Each function below is defined once in `src/` and called by no other file in `src/` or `tools/`. Main's ledger has no open id for
the step. MG-4246 collects three other cases of the same kind, so these five fit there or in one new id.

| Id | Function | What a person misses | What its spec says | Item |
|---|---|---|---|---|
| MG-2181 AC-2 | `classifyCheckpointOrigin` | A checkpoint written by another session is not named when a song is reopened | Studio wording "not changed in this feature" | RP-519, RP-633, RP-746 |
| MG-3055 | `checkRoleCommitments` | A role that relies on a part written later is not reported | Nothing about a route | RP-507 |
| MG-2519 | `decideStopFinish` (called by the research runner, `tests/tools/real_validation.cpp:9081`, by no product path) | No offline finish is offered after a stopped run | "a later id" for the comparison | RP-598 |
| MG-2922 | `roleRecoveryView` | No list of damaged and never tried roles | "a later id"; none exists | none |
| MG-1612 | `branchFromFavourite` | No branch from a favourite version | The window shows the branch already; no caller | none |

MG-2181 is the one to look at first: its acceptance says "is shown to the person". `checkCadencesDefinitionsV2` (MG-877) has no
caller either; its acceptance asks only for fixtures. The test: call the function from the named route and plant "no caller".

## Lost tasks: no id asks for this part

"No id" means: main's ledger was searched with at least two different words and nothing fitted.

| No. | Item | What | Where | Test |
|---:|---|---|---|---|
| 1 | RP-481 | A run record names the system, processor and C runtime | `tools/evidence/run.cpp:549-556` | A record without one of the three fails |
| 2 | RP-468 | One bounded continuation of a cut plan in the studio | `src/gui/ai_song_flow.cpp:193` | Mock cuts the plan once: one more call, plan whole; cut twice: stops and says so |
| 3 | RP-516 | Pitch range, voices and busyness of an infill can be set | `include/midigenesis/generators/edit.h:38-64` | A limit of one octave from the command line holds in the notes |
| 4 | RP-598 | A command makes only the missing sections | compose with a time limit, exit 9 | Stop after 2 of 4: the first 2 keep their hash, 3 and 4 are added |
| 5 | RP-593 | After a cut edit the person is offered a smaller scope | `src/ai/api_verb_route.cpp:299-302` | Mock with a cut reply: the message offers one section |
| 6 | RP-672 | Faults in rule exceptions can be planted | `tests/oracles/theory/main.cpp:81-88` | Remove one exception: the comparison fails |
| 7 | RP-740 | The guide says what happens when a provider fails | `docs/guides/ai-composer.md:942-945` | The text matches the present stop with a message |
| 8 | RP-740 | The LM Studio connection setting for tools is checked and written down | privacy guide, near line 533 | The guide no longer says "unknown" |
| 9 | RP-524 | The window's MIDI export can write the AI mark | `src/gui`, no use of the mark | Export from the window: the mark is in the file |
| 10 | RP-618 | A run that changes and then restores a locked part is reported | lock check of a run | Planted change and restore: one finding |
| 11 | RP-613 | The two palette checks agree on a silent part with a wrong instrument | `src/composer/album_metrics.cpp:719-770` | Same album, both commands, same verdict |
| 12 | RP-605 | The source of a drum velocity is shown | groove report | A velocity from an accent names the accent |
| 13 | RP-537 | Bar of the lead's entry and of the first chorus is reported | song report | Planted entry in bar 9: the report says 9 |
| 14 | RP-721 | Strategies carry a style tag | strategy catalogue | Every strategy has a tag or "neutral" |
| 15 | RP-507 | Wrong facts copied by tracks, and the rate of branch conflicts, are counted | plan check; branch merge | One planted wrong chord, three followers: count 3 |
| 16 | RP-635 | A request that a provider cut because it was too long is recognised | provider reply records | Recorded reply with fewer input tokens than sent text: marked as cut |
| 17 | RP-726 | Scripts kept outside the repository are listed with a home | evidence tool docs | The list names each script and its place |

Lowest priority: fills that listen to the notes around them (RP-536); experiment E17 found no difference. Two need one line of
decision, not work: draft first and encode later (RP-657), criteria added by a musician (RP-515).

**One more sentence in an open id is enough:**

| Item | Open id | Sentence to add |
|---|---|---|
| RP-422 | MG-1836 | Removing a worktree also stops when it holds song files that are not in the index (see below) |
| RP-529 | MG-1374 | The input estimate also counts the reply blocks sent back in a tool loop |
| RP-421 | MG-1329 AC-3 | A sweep that scanned zero files fails |
| RP-377 | MG-1140 | The parts that MG-3980 leaves to it: replays, play order and telling versions apart |
| RP-427 | MG-2148 or MG-2061 | The discovery lab judges a single role against bands of that role |
| RP-770 | MG-3981 | How many seeds of each strategy land inside the bands |

RP-422 can lose songs, but not at the release of a slot (corrected in the second reading). `cmake/agent_slot.cmake:89-97` asks git for new files but not for ignored ones, and songs lie in the ignored
folder `out/`. So a slot with songs counts as clean. Inferred from the code; I did not try it.

RP-529 makes the estimate too low: `src/ai/keys/budget.cpp:79-92` adds text, tool calls and tool results, not the reply blocks that
the tool loop sends back.

## Faults in the engineering ledger

- **MG-3979 and MG-3980 name each other's research items.** MG-3979 (every draw records its whole pool) serves RP-378 but names
  RP-377 and RP-753. MG-3980 (list of weak excerpts) serves RP-377 and RP-753 but names RP-378.
- **MG-1759 contradicts itself.** Its AC-1 says "No new keep-songs command"; its AC-2 asks for that command. This was already found
  on 22 December and is unchanged.
- **MG-4179 is still "pending"**, although its own note says it is closed by its AC-3.

## Not checked

- Only 23 items were compared with the code of today. 77 more rest on the reading of 22 December plus the state of the ids now.
- No test or command was run. Whether the named tests pass was taken from the gate state in the ledger.
- The window parts were read in the code, not seen on the screen.
- `unreached.py` follows file includes. A function without a caller in a file that others include is not found by it. So there may be
  more passed features that nobody reaches.
- RP-575 also asks for the word "dynamics" in the papers; only `manuscript.md` was searched.

## Second reading by the research lead (2026-12-23, 05:22 EST)

**Two corrections.** (1) Releasing a slot deletes nothing: `agent_slot.cmake` only checks out another commit and keeps the folder. Songs are lost when a whole worktree is removed with `git worktree remove`. MG-1836 guards songs that are in the index; songs that are in no index are the gap. (2) `decideStopFinish` has one caller, the research runner. The other four functions have none outside their tests.

**Rulings**

- **Closed:** RP-432, RP-470, RP-516, RP-577 and RP-730, for the reasons above. The code or test was read again for RP-432, RP-470 and RP-730.
- **RP-469: closed.** Its acceptance asks for a fixture, not for a paid check. The good answer is tested at limits 1 and 4, the refused one at 2. The paid check stays MG-3516.
- **RP-468: stays open** until the studio part (lost task 2) has an id. The runner meets the words of the acceptance, but a person who uses the studio still loses a cut plan.
- RP-672 stays open.

The 17 lost tasks, the 6 sentences and the five unreached features went to engineering.
