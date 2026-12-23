# RP-314: do critiques say things that the record supports?

2026-12-23 (EST), group R70. Exploratory. The earlier review is `rp314-318-results-review.md`; it left one part open: the
rate of unsupported statements in stored critiques. No provider, build or product program is used here.

## 1. Method, fixed before any critique was read

At this point I had read the RP-314 entry, the earlier review, section 13 of `rp413-statistics-recheck.md`, the E48 result
page and file names with sizes. I had read no critique text.

**What counts as a critique.** Text or fields by a real model, a mock or the rule-based critic that say something about one
named song or candidate. A bare score, a plan, a prompt, a review of a paper or of code, and a person's verdict do not count.
A sentence by the author of a lab page about a song does not count either, unless the page says that a model wrote it as a
critique.

**Which files are open.** Only files committed under `docs/lab` and named by a result page. Closed: raw request logs,
checkpoints of paid runs, reply texts of the factory 400, and every path with a closed word in its name.

**When there is enough.** At least 10 critiques about at least 6 songs, where the notes of the song, or the record that the
critique was given, are also committed. Below that no rate is given as an answer; single results may be listed.

**One statement** is one claim about one property at one place. "Bars 1 to 8 are dense and stay on C" is two statements.
Advice ("add a rest") and praise or taste ("dull") are not statements of fact; they are counted apart.

**Verdicts.**

| Verdict | Rule |
|---|---|
| supported | The notes or the record show it. A number must be equal after rounding to the digits given. A bar range must match in full |
| contradicted | The notes or the record show something else |
| cannot be told | The property has no fixed measure, the file is missing, or the words allow both readings |

A vague word ("busy", "narrow") counts as supported or contradicted only when the statement also gives a number, a place to
compare with, or a named limit. In doubt: cannot be told.

**Numbers.** Share of each verdict per critique, then the mean over songs, with a 95% interval from 10,000 draws of whole songs
(seed 314). A random fifth of the statements (seed 314) is judged again later without looking at the first verdict.

**Two planted statements** test the rule and the note reader `rp314-critique-support/song_facts.py`. The song is
`docs/lab/songs/midi/folk_hill_road_E_s1.mid`.

| Planted statement | Truth | Must come out as |
|---|---|---|
| "The bass plays in all 64 bars and never goes above MIDI note 55." | true | supported (two statements) |
| "The drums play in all 64 bars." | false: they play in 32 | contradicted |

## 2. Answer

1. **No rate can be given. There are 0 stored critiques to judge.** No file under `docs/lab` holds the text of a critique
   that a named model or a mock wrote about a song. RP-314 stays open. Section 3 lists what I looked at.
2. **The checker planned for this job gives wrong labels on sentences that name bars.** By reading the code, this explains the 377 of
   709 sentences in E48 whose cause "is not known". The critic was right and the checker was wrong. Section 4.
3. The study in section 6 fills the gap without a paid call. It must not use the checker until item 2 is repaired.

The two planted statements came out as they should. The note reader gives BASS 64 of 64 bars with top note 55
(supported, twice) and DRUMS 32 of 64 bars (contradicted).

## 3. What is stored

| Place | What it holds | Critique text? |
|---|---|---|
| `tests/r6/critique/stored/manifest.json`, named in `rp314-318-results-review.md` | 6 items from 2 model critiques of one song (MG-642): facts, ids and hashes. Its own note says that it copies no reply text | no; the source files are lost |
| the same file, `not_selected` | why the other recorded runs (MG-201, MG-286, MG-375) were left out: no stored critique text | no |
| `engineering/rounds/round6/results/E-47`, `E-48` | counts per song; the stored part did not run | no |
| `rp212-qwen-critique-calibration.md` | plan and empty tables for a local model as critic; no request was made | no |
| `claude-code-arm/`, `midi-tooluse-traces.md` | how runs went, tool names, hashes | no |
| `songs/`, `songs2/`, `ep-pilot/`, `mcp-trial.md` | song pages by their author, with remarks on the author's own songs | not a critique by the rule in section 1 |
| `cycles/*/review.json` | 13 short decision notes by "implementing agent", no model named, on single test lines | nearest thing; see section 5 |

So the limit is not the sample size. One song and two critiques were ever listed, and their text is gone.

## 4. Why the checker rejects true sentences about bars

In E48 the program wrote the critic's own findings as sentences ("*metric* is 0.300 in bar 7.") and gave them to the checker
together with the song. The checker ran the same critic again and compared each sentence with those same findings. The critic gives
the same result each time (24 of 24 songs, `E-48/result.json`), so every sentence is true and the right answer is 0 flagged.

Three steps in the code break this. The lines are the same on main and on the recorded build 3190b5597.

| Step | Where | Effect |
|---|---|---|
| A finding is stored with the name of the section it starts in. Its bars are dropped | `src/orchestration/critique_check_guard.cpp:122-134` | Two findings in one section can no longer be told apart |
| The first fact for that metric and section is used | same file, 31-38; `critique_check_match.cpp:73` | The second true sentence is compared with the first finding: "contradicted: number" |
| The stated bars must fit inside that one section | `critique_check_match.cpp:86-89` | A finding about a whole track or a phrase across two sections: "contradicted: locator" |

`checker_model.py` copies these steps for made-up findings (output beside it):

| Sentence | Truth | Label |
|---|---|---|
| one finding per section, 2 sentences (control) | true | supported, twice |
| second finding of a metric in the same section | true | contradicted: number |
| finding for a whole track, bars 1 to 16, two sections | true | contradicted: place |
| "0.300 in bar 7", where bar 7 measures 0.500 and bar 2 measures 0.300 | **false** | **supported** |

- The two reasons are the two that E48 shows: 243 numbers and 134 bar ranges. It also explains the 0 "unsupported": each
  metric always has at least one located fact.
- The last row is the other side of the fault: a wrong bar inside the right section passes.
- The test set behind "200 of 200 caught, 0 of 200 flagged" cannot show this. Its 96 located facts never hold two for the
  same metric and section (`tests/r6/critique/validation_set/facts.json`, counted here).
- MG-2705 (pass) measures the checker's error rates on that same test set, so it does not see the fault either.
- The product uses the same check to mark comments of a model on the critic's findings
  (`src/orchestration/independent_critic.cpp:245-246`). A true comment about a bar can get "[contradicted: number]".

**How sure.** The code was read and modelled, the program was not run. I did not match the 377 sentences one by one: the
recorded calls are not in `docs/lab`. One free check settles it: for each flagged sentence, look for a fact in the same reply with
the same metric and value. This reading predicts 377 of 377.

**Proposed for engineering (new id; MG-747 is passed).** Keep the first and last bar and the track in each located fact; compare
a sentence with the fact that has the same bars, else the same section. Tests: the four rows above, and the
critic's own sentences for the 24 E48 songs with 0 flagged.

**Proposed for the papers (not edited).** `manuscript.md`:1097 and `technical-report.md`:1534 say "the cause is not known".
After the free check: "The cause is in the checker: it keeps only the section of a finding, not its bars, so true sentences about
bars were called contradicted." The 200 of 200 result should then say "for sentences with at most one located fact per metric and section".

## 5. Side check: the 13 lab-cycle notes

These do not count for RP-314: no model is named, the author read the numbers from a printed report, and they judge one test line, not a
song. They show what the rule of section 1 gives on real text. `cycle-notes.tsv` holds the statements, `cycle_notes.py` the test.

- 38 statements: 37 supported, 1 contradicted, 0 cannot be told. Mean share supported per cycle 0.958, 95% interval 0.875 to
  1.000 over 8 cycles.
- The wrong one is in `cycles/c02_bass_common_practice/review.json`: "bass lines alone have a chord-tone ratio of 1.0 (or
  about 0.75)". The report also has 0.50, 0.56 and 0.59 (candidates 004, 005, 014, 015, 020, 021). The conclusion, outside
  the band, still holds.
- Second look at 8 statements drawn by the seed: 8 of 8 the same. This is weak: same reader, same hour. The script test
  also agrees on all 38, but I wrote the tests too.

## 6. Study without a paid call

**Question.** What share of a local model's statements about a song is supported, contradicted or cannot be told?

| Part | Choice |
|---|---|
| Songs | the 24 committed songs in `tests/fixtures/r6/main/songs/` |
| Critic | `studio critique s5a --provider local:qwen` (exists on main), local server only, 0 USD; 2 replies per song = 48 critiques |
| Kept | reply text, facts given, plan, hashes, model file and program version, committed under `docs/lab`, so that the text is not lost again |
| Rule | section 1, unchanged. Two readers who do not see each other's labels, on all statements; report their agreement |
| Two rates | against the facts that the model was given, and against the notes. A statement can follow its facts and still be wrong |
| Controls | per song one true and one false planted sentence, mixed in. If a reader misses more than 2 of 24 false ones, stop |
| Numbers | share per critique, mean per song, interval over songs |
| Checker | its labels are compared with the readers' labels only after the repair in section 4 |

Expected precision with 6 statements per song (simulated, seed 314): about 0.06 either side at a true share of 0.1, 0.08 at 0.2, 0.10
at 0.5. That can tell "one in ten" from "one in two", not "one in ten" from "one in six".

Needs: the owner's machine with the local model loaded, and a go, because experiments were ended on 2026-12-12. It can share its
requests with RP-212 (312 local requests planned) if that study keeps its replies; the RP-212 songs then also carry planted faults.

## 7. Not read, not done

- Closed or outside the brief, not opened: request logs, checkpoints, reply texts of the factory 400, everything in the
  private output repository, including the 24 recorded E48 calls.
- Candidate files were found by name and by a word search over the 5,351 open files of `docs/lab`, not by reading every file.
  Some result lists were cut at 60 to 150 lines, and the idea inventory, the source register and the old review folders were
  left out of the lists. A critique hidden there, or one that uses none of the search words, could be missed.
- Nothing was built or run except the three scripts in `rp314-critique-support/`.
- Whether a real model comment ever got a wrong mark in the product was not measured.

## Settled by the recorded calls (research lead, 2026-12-23, 03:56 EST)

`rp314-critique-support/e48_recount.py` compares every critic sentence of E48 with the critic's own finding in the recorded calls of the same song (metric, value to three places, first and last bar).

| Label of the checker | Sentences | Equal to a finding |
|---|---|---|
| contradicted: number | 243 | 243 (each was compared with another finding, whose value differs) |
| contradicted: place | 134 | 134 |
| supported | 332 | 332 |

**So all 377 are errors of the checker.** "True" means here: equal to what the critic measured. Whether the critic measures well is another question.

**The current build 5a4c65af3e does the same.** For main-05 it calls 30 of the critic's 64 own sentences contradicted, as in E48. It also passes a sentence with a wrong bar: "harmony.dissonance_rate is 0.195 in bar 17."
is called supported, while the critic found this value in bar 16 (one sentence tried).
