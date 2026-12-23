# The 17 lost tasks: open, done here, or not worth doing (2026-12-23)

Group R90. The tasks come from [rp-open-items-1223.md](rp-open-items-1223.md), part "Lost tasks".

## Plan (written before the results, 2026-12-23 07:05 EST)

Inputs: research/paper at 3bf26349c5, main at c5a5429958, and the branches that engineering has not merged yet.

1. **Still open?** For each row the named place is read again on main. Then the unmerged branches are searched for an id, a spec
   folder or a commit on the same subject, because engineering received the list at 05:22 EST.
2. **From documents and recorded data.** Expected before the work: rows 7 and 8 (guide text), 14 (style tags), 15, 16 (counts over
   recorded numbers) and 17 (list of scripts). Rows 12 and 13 may be answered in part from recorded songs. A count uses only numeric
   fields and song files, never prompts, replies or request logs.
3. **Everything else** becomes one ledger row: title, question, acceptance, who.
4. **Not worth doing** needs a reason in one sentence.
5. **Paper sentences.** For each row the three papers are searched for a sentence that depends on the missing part. If one says more
   than is known, a pair is proposed.
6. **Check of the method.** For three rows called finished: the evidence that would show the opposite is named first and then looked for.

What would count as failure of this page: a row called "still open" that a branch already holds, or a count without a planted case.

## Results in short

- **Row 7 was wrong in the list, and also in my first draft.** The window "Generate > Compose" does continue offline by itself
  when a model fails, and says so. Only "Compose with AI" stops and asks. The guide should name both.
- **Row 1 is half done already.** All 45 stored offline bundles name the C runtime. Only one, E46's, names the Windows version and
  the processor.
- **Row 17 is urgent.** 22 scripts exist only as one copy on one disk. Among them are the driver scripts of the paid lanes, whose
  hashes our records cite. Five other named scripts are gone.
- **Row 16 is closed for the recorded local runs:** 0 of 959 sends reached the model's length limit.
- **Row 14:** the draft table is made. A tag taken from a strategy's name would be wrong at least once.
- Sorted: 8 rows need a new ledger row, 5 need a sentence in an open id, 1 needs a guide edit, 1 a copy job, 1 is finished and
  1 is not worth doing.

How a statement is known: **ran** = a script beside this page, with its planted cases passed; **read** = code or a page was read;
**inferred** = a conclusion from those. The code is main at c5a5429958. No build, test or product command was run.

"No id" means none in a ledger that I can read. The highest id there is MG-4287. Commits on branches already use ids up to MG-4363,
so engineering may have allocated a row that I cannot see. Their commit titles since 22 December name none of the 17 subjects.

## The 17 rows

| No. | Item | Still open? | What was found or done | What follows |
|---:|---|---|---|---|
| 1 | RP-481 | Partly | Ran: 45 of 45 bundles name ucrtbase 10.0.26100.10248; 1 names Windows version and processor. Read: the run record itself (`tools/evidence/run.cpp:169-231`) names none of the three | New row A; paper pair 1 |
| 2 | RP-468 | Yes | Read: `setContinuation` is called only by tests and one test tool; the studio asks once (`src/gui/ai_song_flow.cpp:193`) | New row B |
| 3 | RP-516 | Yes | Read: the limits (`edit.h:38`, MG-1496) are set only by a test | New row C |
| 4 | RP-598 | Yes | Read: a stopped `compose` lists the missing sections, and nothing takes that list | New row D |
| 5 | RP-593 | Yes | Read: no message offers a smaller scope | Sentence in MG-3996 |
| 6 | RP-672 | Yes | Read: four faults can be planted, none in an exception to a rule | New row E |
| 7 | RP-740 | Yes, but different | Read: see "Guide text" below | Guide edit, no id |
| 8 | RP-740 | Partly | Read: the privacy guide already says that MCP settings are unknown and should stay off; the program reads only the prompt-log setting | New row F |
| 9 | RP-524 | Yes | Read: only `studio export --ai-provenance` writes the mark. The spec of MG-4146 also names only that command | Sentence in MG-4146 |
| 10 | RP-618 | No | Read: not worth doing, reason below | Nothing |
| 11 | RP-613 | Yes | Read: one check counts a part without notes, the other skips it | New row G |
| 12 | RP-605 | Yes | Read: no code names the source of a drum velocity | Sentence in MG-2616 |
| 13 | RP-537 | Yes, in the program | Ran: measured on 1,450 recorded song files, table below | New row H |
| 14 | RP-721 | Yes, in the program | Ran: draft table for all 299 strategies ([style-tags.tsv](lost-tasks-1223/style-tags.tsv)) | Sentence in MG-2148 |
| 15 | RP-507 | Partly | Read: conflict counts are already asked for by MG-1937 AC-2; the wrong chord with three followers is not | Sentence in MG-2703 |
| 16 | RP-635 | No | Ran: 0 of 959 local sends cut; paid sends were answered before in `turn-limit-in-paid-runs.md` | Finished; a correction below |
| 17 | RP-726 | Copy job open | Ran: list of 30 scripts ([outside-scripts.tsv](lost-tasks-1223/outside-scripts.tsv)) | Copy job, no id |

**Row 10, why not.** Every stored change is checked against the version before it, only a person may change a lock, and each lock
change is its own entry in the history, so a change and its restore can be seen there (`src/workspace/service.cpp:605-672`).
A limit remains: a program with shell access can pass `--allow-lock-override`; that is the subject of MG-1622.

## Ready ledger rows

All are for engineering. The order is my view of their use: D, B, C first; A, G next; F, H, E last.

| Row | Title | Question | Acceptance, with the planted fault |
|---|---|---|---|
| A (1) | A run record names the Windows version, the processor and the C runtime | On which machine was this run made? | A new `manifest.json` has all three, and no computer name. A value that cannot be read is written as "unknown". Two runs that differ only here still compare equal; old records are read as before. Planted: a record without the processor fails the check |
| B (2) | One continuation of a cut plan in the studio | Can a plan cut at the length limit be finished without starting again? | The cost of both requests is reserved before the first, and the person sees "continuing once". Mock cuts once: two sends, one whole plan. Mock cuts twice: it stops, says so and offers offline. Reservation refused: no second send. Planted: a third send fails the test |
| C (3) | Limits for new bars can be set from the command line and the window | Can a person ask for "only this octave, at most two voices"? | Lowest and highest pitch, notes per bar, voices and busyness are accepted and refused as in the library. `--low 48 --high 60` gives no note outside. Planted: the option accepted and ignored |
| D (4) | Make only the missing sections of a stopped song | Can a song stopped by its time limit be finished without a new start? | Stop after 2 of 4 sections; the new command adds 3 and 4, and the first two keep their hash. A changed request is refused. Planted: section 2 made again |
| E (6) | Faults in the exceptions of the theory rules can be planted | Would the comparison notice a missing exception? | One planted fault each for the octave shift, the step exemption, the inner voices and the end of the window; each makes `compare` fail. Planted: a fault that changes nothing is reported as "not caught" |
| F (8) | LM Studio's tool-server settings are read as on, off or unknown | May the local server open other tools to its callers? | First the real names of the settings are taken from an LM Studio settings file (from the owner; I did not look for one). Three fixture files give on, off and unknown. Planted: a missing setting reported as off |
| G (11) | One palette rule for both album checks | Does a silent part with a foreign instrument count? | Proposed: a part without notes does not count. The album report and `studio album check` agree on a silent foreign part, a percussion part and a sounding foreign part. Planted: the old rule left in one of the two |
| H (13) | The song report names the bar of the lead's first note and of the first chorus | How long until the listener hears the main tune? | Planted lead entry in bar 9: the report says 9. No lead or no chorus: "none", not 0. No good or bad verdict. Planted: PRECHORUS counted as chorus |

## Sentences for open ids

- **MG-3996 AC-1 (row 5).** After a cut edit the message offers to try one section. Nothing is sent until the person asks. Planted: the
  offer left out.
- **MG-4146 AC-3 (row 9).** The studio window has the same setting, off by default, and File > Export MIDI writes the same mark as the
  command line. The spec is written and does not have this. If its work has started, make it a new row.
- **MG-2616 AC-5 (row 12).** The report names what set a drum velocity: accent, energy, scale or performance. Planted: an accent
  reported as energy. Low priority.
- **MG-2148 AC-2 (row 14).** Every strategy has a style tag or "neutral"; the table beside this page is the draft. Planted: a strategy
  without either.
- **MG-2703 AC-1 (row 15).** One wrong chord in the plan with three parts that follow it gives the count 3. Planted: only the first
  follower counted.

## Guide text (row 7)

The guide describes a second model that answers after a failure (`docs/guides/ai-composer.md:942-945`). The two functions that do
this (`sendWithLocalFallback`, `sendWithVisibleFallback`) are called only by tests. What the program does (read):

- **Generate > Compose** with a model makes the song with the offline planner, announces it, and sends nothing again
  (`src/gui/mainwindow.cpp:1597-1608`; test file `tests/gui/test_mg4051_compose_fallback_announced.cpp`).
- **Compose with AI** stops, names the cause and waits for the person (`src/gui/ai_song_flow.cpp:90`, `:327-338`).

Text to put in place of the four lines:

```text
**No silent fallback.** When a model request fails, MidiGenesis never asks another model by itself, neither a remote one nor
a local one. Generate > Compose then makes the song with the built-in offline planner and says so: the status line reads "made
offline: the AI plan failed (see notices)", and the notice names the cause. Compose with AI stops instead, names the cause and
offers **Continue offline**. If you cancel a Compose job, your song stays as it was.
```

The later line 1345 ("the studio names the cause and offers **Continue offline**") needs "in Compose with AI" added.

## Numbers (ran)

**Row 13, `lead_entry.py`.** Bars count from 1. Each different file counts once.

| Folder | Files | With a lead track | With a chorus | Lead's first bar: middle, 90 of 100, latest | Middle chorus bar | Lead first heard in or after the first chorus bar |
|---|---:|---:|---:|---|---:|---:|
| rp031 | 170 | 104 | 118 | 5, 25, 33 | 13 | 32 of 91 |
| rc1-supp | 486 | 264 | 296 | 5, 25, 41 | 13 | 70 of 223 |
| midi | 624 | 379 | 400 | 5, 21, 45 | 17 | 56 of 314 |
| midi-production | 170 | 98 | 143 | 5, 5, 37 | 17 | 2 of 86 |
| Sum | 1,450 | 845 | 957 | | | 160 of 714 |

A lead is known only by its track name, so 605 files have none that the script can see. Several files can be versions of one song. The
numbers say nothing about quality.

**Row 14, `style_tags.py`.** 18 of 299 strategies get a tag, 281 are neutral. The tags are a proposal from words and from the 52 genre
profiles; no person has checked them by ear. `drums_ambient_pulse` shows the risk: jazz and downtempo profiles pick it, and no ambient
profile does.

**Row 16, `input_cut.py`.** Eight local run folders (MG-286 and MG-375), model loaded with room for 66,048 tokens. The largest input
was 20,247 tokens, the largest input plus answer 28,439. The program refuses a request that is too long only if it knows the
model's limit (`src/qt/llm.cpp:601-606`); with an unknown limit nothing is checked. MG-1374 (third point) already asks for this.

**Row 17, `outside_scripts.py`.** Tracked pages name 30 scripts outside the repository: 25 exist, 5 are gone. Of the 25, two have a copy in the
repository and one in MidiGenesis-out. For the other 22 the copy job is: read each for secrets, copy it unchanged to MidiGenesis-out
and check its hash. Gone: `out/rp178/area6/drive.py`, `out/rp178/area8/links.py`, `out/rp181/rp181_classify.py`,
`out/rp183/keycalc.py`, `out/standin.py`. MidiGenesis-tmp holds many more scripts that no page names; they are not in the list.

**Seen on the way.** In MG-375, 59 replies that stopped at the length limit are recorded as "ok" (40 of 178 without tools, 19 of 396
with tools). MG-3996 AC-4 asks for the stop reason in the call record, but only for the AI edit commands.

## Check of the method: looking for the opposite

| Finished row | What would show the opposite | What was found |
|---|---|---|
| 7 | A product route that does continue after a failure | **Found.** My first text said that every request stops. A search for callers led to Generate > Compose. The text above is the corrected one |
| 16 | An input that drops in the middle of a role's work | In MG-375, two drops after a tool call, to 1,076 and 1,093 tokens. In MG-286, 14, each at the start of the next song. 80 of 81 requests that begin a new role lie between 1,000 and 1,150 tokens, so both look like a new role (inferred). A cut at 66,048 can't give such numbers |
| 17 | A copy under another name or on another branch | Git was asked for the exact bytes of all 25 files: it knows only the two already listed. MidiGenesis-out was searched by hash, not by name |

## Corrections of earlier pages

- `rp-open-items-1223.md` row 1: the C runtime is recorded, in the bundle. Row 7: see above. Row 8: the guide is right to say "unknown".
- `rp-loop-o`, RP-635: MG-2229 is about a length limit of a *metric*, not of a request. MG-1374 is the right id.

## Proposed paper pair

**1. RC1 environment, `manuscript.md`**

```text
OLD: all 46 frozen release files.
NEW: all 46 frozen release files. The 45 stored offline evidence bundles all name this C runtime; only E46's also names the Windows version (10.0 build 26300) and the processor (Intel Core i9-14900K).
```

The papers were searched for sentences that depend on the other rows (continuation, palette, fallback, style tag, AI mark, pitch
range). None says more than is known.

## Not checked

- No build, test, product command or provider was used, so "there is a test" means that the test was read.
- Not opened: prompts, reply texts, request logs, LM Studio settings, and the 25 scripts themselves (only hashed).
- In the bundles, 4,708 files were left out because of their names (prompts, replies, logs, audio, MIDI). 137,685 files were searched.
- Other backup places for the 22 scripts, outside this disk, were not looked for.
- Nobody else has read this page.

## Second reading by the research lead (2026-12-23, 07:39 EST)

- The paper pair is applied. The eight rows, the five sentences and the guide text go to engineering as proposals.
- **Row 17:** the 22 scripts were searched for keys and passwords by pattern; none was found. They were not read line by line.
- The code readings (rows 2 to 9, 11, 12, 15) and the counts were not repeated.

**Row 17 done (2026-12-23, 07:43 EST):** Music read all 22 scripts and put them into the private results repository, folder rc1-supp/drivers-outside-1223, commit f2a5a028cf, with SHA256SUMS. They never go into this repository; pages name them by file name and hash only.
