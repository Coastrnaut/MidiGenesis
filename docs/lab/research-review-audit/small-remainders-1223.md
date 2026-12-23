# The small open remainders of 21 research items (R101, 2026-12-23)

Branch research-runs101, from origin/research/paper at c401a7ae1a.

## Plan (written before any remainder was judged)

Items: RP-189, 221, 224, 269, 323, 415, 417, 419, 424, 486, 489, 490, 494, 502, 591, 671, 702, 725, 735, 751, 761.

1. For each item, copy the remainder from the last outcome line and the acceptance text from `docs/lab/paper/ledger.json`.
2. Look whether the remainder is still true today: the page it names, the code on main at c5a5429958 (`git show`), the engineering
   ledger copy (06:52 today) and the list of ids allocated after it.
3. Give one verdict: **finished** (evidence beside the acceptance text), **finished here** (text or page in docs/lab), **waits for
   engineering** (an id that I read and whose text covers the point; else a ready item with evidence, change, test and plant), or
   **close, not worth it** (reason; the lead decides).
4. An engineering id covers a remainder only if its title or acceptance asks for it. A passed id must also show in the code.
5. The eleven rejected ideas in `docs/lab/paper/findings-backlog.md`: exact old and new row, tried on a copy.
6. Method check: five items by `random.Random(1223).sample(list above, 5)`; for each, look for evidence for the opposite verdict.

Nothing is run from the product. No ledger, paper or frozen file is changed. Each finding says ran, read or inferred.

## Answer in short

| Verdict | Items |
|---|---|
| Finished: the acceptance text is met or its last point has a ruling | RP-269, 417, 419, 489, 490, 702, 751 |
| Finished with this page (small texts for the lead to apply) | RP-486; RP-189 after its number is changed from 19 to 22; RP-735 except for a few licence notes |
| Research part finished, waits for an engineering id that exists | RP-221, 323, 502, 591, 725 |
| Waits for engineering, with a ready task below | RP-415, 424, 494, 671 |
| Close the rest as not worth it (the lead decides) | RP-224 |
| One step of the lead | RP-761 |

Six remainders were no longer true: the backup of RP-489 exists, the content-refusal rule of RP-751 was recorded on 2026-12-10, the closeout
sign-off that RP-189 and RP-323 waited for is given, the review findings of RP-486 have had a disposition since 2026-12-10,
the four lost scripts of RP-419 are stored, and `entry analyze` in RP-494 does write files.

## The 21 items

"Ran" means a small script or a hash; nothing of the product was run. "Read" at main means commit c5a5429958.

| Item | Remainder, and is it true today? | Verdict and evidence against the acceptance text |
|---|---|---|
| RP-189 inventory | Recount of the documents. True, but the closeout is signed (2026-12-12; update 2026-12-16), so nothing blocks it | **Finished for research, after one correction.** Every one of 3,032 files has a disposition; on main 2 of 249 research files have none: `docs/lab/paper/rules/RP-723-rules.md` and `docs/lab/paper/v2/closing-records-2026-12-12.md` (ran). On the branch 466 of 3,454 have none, nearly all pages written since 12-12 (ran). The recount and its permanent test are MG-1126, with MG-1099, 1121, 1122 and 1125 (all pending, read). The acceptance text says 19 living documents; the target is 22, also in MG-1099 and MG-1121 |
| RP-221 MIDI checks | Two checks missing, two to change. True | **Waits for MG-4163** (pending): its AC-1 to AC-4 are the four points (read). The ten other checks have their planted pass and fail |
| RP-224 plain English | Three long documents and two old statements. True | **Close the rest.** `candidate-studies.md` (1,164 lines) belongs to a parked study, `findings-backlog.md` (1,080) and `reviews.md` (1,443) are dated records cited by line number. A rewrite helps few readers and risks numbers. Both old statements are false today: text below. MG-3262 (pending) brings a word check |
| RP-269 generator | Extra references lost on a rebuild. No longer true | **Finished.** Ran on a copy: the rebuild gives the same files, no difference. Planted: a reference typed into `bibliography.bib` stops the rebuild with exit 1 and its name |
| RP-323 placement | Waits for the sign-off, MG-1099 and locator rows. The sign-off is given | **Waits for MG-1099 and MG-1121** (pending). The bytes of the five protocols are proven. The hand-off files have rows in `lab-dispositions.tsv` (67 under `reference/`, 32 under `cycles/`; ran). The spend plan still stands on main (read). Deleting comes after the readers are changed, as the acceptance says |
| RP-415 interval reports | Export lacks fields. True, but smaller | **Waits: task A.** The calculation already gives method, level and the discordant count (`experiment_stats_proportion.cpp:229-252`, read). No version and no achieved level in the code (ran, word search). MG-1914 and MG-1915 do not ask for them (read). Research still owes one published example each for the paired, Hodges-Lehmann and single-proportion methods; no such paper was found by file name in the archive |
| RP-417 run reports | Seeds 6-10 row, other closeouts unchecked. No longer true | **Finished.** `manuscript.md:1239` says seeds 6-10 are not registered and not run; the owner closed that point (RP-267). Read today: `lanes/exploratory-closeouts.md` gives a balance line per lane, not-run units with reason, censored pairs, attempts, and billed beside booked cost; `rp193-supplement-report.md` gives planned and ended units per block; `rp031-report-v2.md` lists all 73 attempts with class and cost |
| RP-419 run identity | Lost scripts and unrecorded settings. Partly true | **Finished.** The four scripts are in `C:/GIT/MidiGenesis-out/rc1/round-level/scripts/` and their hashes equal the recorded ones (ran). What 71 paid lines never recorded cannot be recovered; the technical report says so (line 2265). No RC1 result uses a local model |
| RP-424 test harness | Seven ids and one new task. True | **Waits** for MG-1775, 2675, 1728, 1816, 2093, 2158, 1940 (all pending) and **task B**. The repair count is still a constant (`llm_song_plan.h:66`, read). The song factory already pins its arm file by hash (MG-3656, pass; `factory_provenance.cpp:119`), so task B is smaller than written before |
| RP-486 paper fixes | Dispositions, guide links, four-lens review. First point no longer true | **Finished with this page.** `agents-1210b/b76/r19-36-rev-closeout.md` gives REV-01 to 18 one disposition each; its three rows that waited for results are done: REV-11 and REV-14 (`reviews.md:53`, `:56`) and REV-17 through XC-25 (closeout checklist, line 299). Ran: the new text of each of the 49 findings in scopes A, B and C is in its file; the 101 of scope D are the advisory review's requests, disposed in the same page and `rev18-reconciliation.md`. Guide sources: table below. A new four-lens review of the filled paper was not found. I propose to reject it: XC-25 and XC-27 read the filled text, a referee review followed, and the owner plans no publication now (RP-487) |
| RP-489 archive backup | Files not in the backup. **False** | **Finished.** Ran `backup_check.py`: 22 of 22 works in the MG-doc archive have the recorded hash. Measuring X8 again belongs to a later study (RP-190) |
| RP-490 schemas | One schema, one deliverable check. True | **Finished:** each finding has a run and a recorded result. The product faults are MG-3927, MG-1899 and MG-4218; the list of changed notes with old and new is MG-1789 (all pending) |
| RP-494 comparison tools | Defects still there. True for all but one | **Waits** for MG-1946, 2267 and 3925 (pending) and **task C**. Read at main: only the first difference is kept (`equiv_compare.cpp:89`), an excluded name counts at every depth (`:107`), and both sides run dry (`equiv_run.cpp:200`). `entry analyze` writes `raw.json` and entry files into the run folder (`entry.cpp:347-419`), so "only prints" is not a defect of today; that the final result goes only to the output is its design |
| RP-502 settings | Untried combinations. True | **Finished for research:** the acceptance lets untried combinations be reported as unknown, and they are named. Engineering: MG-4183 (silent part), 4184 (REGISTER value without effect), 4185 (TENSION help) |
| RP-591 register checks | Two checks left. Partly true | **Waits for MG-3446 and MG-3447** (pending). Until then: `build_sources.py --check-duplicates` finds 0 duplicates; `register_flags.py` finds 20 links with a proposed downgrade, none still counted, and names 5 well-reviewed links that are not counted because source or hash is missing (all ran; planted downgrade found) |
| RP-671 separate outcomes | No model or offline mark per section. True | **Waits: task D.** MG-2187 AC-3 labels the whole song only (read). The other four pairs are met or placed (`rp-statistics-wrap.md`, section 6) |
| RP-702 small tools | Two ids. True | **Finished:** every ask has an id (MG-1759, MG-3446) or a ruling; the cost of flushing was closed by the lead on 12-22 |
| RP-725 time limits | Two ids. True | **Waits for MG-1842 and MG-1755** (pending). No such limit is in the code (ran, word search) |
| RP-735 citations | Tool for file and line statements, licence notes. First point done here | **Split.** `code_lines.py` checks every "file:line" in a paper at the commit its text names. Ran: 120 places, 0 with a missing file or line; 50 confirmed by a name beside them, 70 need a reader. `paper-code-statements.md` read statements of the same papers; I did not match them place by place. Planted: a missing file and a line past the end are found. The rest (121 labels without an arXiv number, 175 labels from OpenAlex, one "licence unverified" in `genre-statistics.json`) needs web access; I propose one new small item. The many faults of public pages were given to engineering |
| RP-751 methods | Refusal rule owed. **False** | **Finished.** The rule is recorded: a content refusal counts as a failure of the assigned arm, Q = 0, no repair (`study400-floor-trigger-record.md:60`, owner 2026-12-10 17:50 EST). The E59 test has its "not computed" note, which the acceptance allows; the test itself is MG-2749 |
| RP-761 leftovers | Memory notes and worktrees. True | **One step of the lead.** The ledger question is decided (RP-723). The two worktrees (`freeze-mg769`, `rc1-exec`) still exist (ran, `git worktree list`). They must stay until the reproduction is reviewed (checklist XC-37, ruling 179), and Windows and macOS are still owed. Duplicate notes: list below |

## Ready tasks for engineering

**Task A (extend MG-1914 and MG-1915), from RP-415.**
*Evidence:* the export has no method version, no achieved level, and no separate "both" and "neither" counts.
*Change:* every comparison export names the interval function and its version, the requested level, the achieved level or "not
computed", the rule for zeros, and the counts both, first only, second only, neither. *Test:* the exports for 27, 0, 0, 27 and
34, 20, 1, 5 hold every field and equal the stored values. *Plant:* one field removed, and counts that do not add up to the
number of pairs; both are refused.

**Task B (new, after MG-1775 and MG-2675), from RP-424.**
*Evidence:* a harness run records its settings but not where they differ from the studio. *Change:* a song run outside the
factory reads its settings from one file named with its sha256, and both kinds of run record each setting that differs from the studio
default. *Test:* a file with the defaults gives the same outgoing request as the studio in a run without sending, and an empty list of differences.
*Plant:* one changed setting must give a list with exactly that one; a file with another hash is refused before any send.

**Task C (extend MG-2751), from RP-494.**
*Evidence:* the lines named in the table; `equiv_run.cpp:269-275` records an `--input` file that neither run receives.
*Change:* an exclusion names one path; an `--input` file reaches both runs or is refused; the record says "dry" when the runs were dry.
*Test and plants:* two results that differ only in `cells[0].host` while `$.host` is excluded are reported as different; a changed input
changes the recorded arguments of both runs or is refused; the record of a dry comparison holds the word. Each case fails today
(inferred from the code).

**Task D (extend MG-2187 AC-3), from RP-671.**
*Evidence:* the result names model or fallback for the whole song. *Change:* the song record marks each section as model-written,
offline or mixed. *Test:* a mock model writes two of three sections and the third falls back; the record shows two and one.
*Plant:* a record that calls all three model-written is refused.

## Texts for the lead to apply

None of these files is a paper. All old texts occur once.

**1. `docs/lab/songwriter-guide.md`**

```text
OLD:   statement of a theme. `VARIATION` moves engine notes to neighbouring chord tones. `VOICING` is recorded only
NEW:   statement of a theme. `VARIATION` moves engine notes to neighbouring chord tones. `VOICING` reshapes the chords of engine
```

```text
OLD:   (`mgl.compile.no_effect`). See [docs/mgl/grammar.md](../mgl/grammar.md). The lab trials predate these changes
NEW:   tracks that play chords (at build 3190b5597 it was only recorded). See [docs/mgl/grammar.md](../mgl/grammar.md). The lab trials predate these changes
```

```text
OLD: This synthwave layout cut clashes from 0.68 to 0.11:
NEW: This synthwave layout cut clashes from 0.66 to 0.11:
```

```text
OLD: These are lab rules, not product documentation. Every rule cites the lab evidence it
NEW: These are lab rules, not product documentation. The source of each rule, or that it has
```

```text
OLD: comes from. That evidence is metric values only:
NEW: none, is listed in [one table](research-review-audit/small-remainders-1223.md). The lab evidence is metric values only:
```

```text
OLD: - Whether 12 tool turns are better than 6: study T1b has no reported result here yet.
NEW: - Whether 12 tool turns give better songs than 6. In study T1b more plans were accepted with 12 (60 of 60 against 52 of 60, medium effort) at a similar cost per accepted plan; nobody compared the songs.
```

Why: VOICING changes notes today (`docs/mgl/grammar.md` at main, lines 176-180; MG-3829 passed). The trial record in the same
guide says 0.66, and no source for 0.68 was found. T1b has its result in the table of `manuscript.md`, Section 6.4 (line 1474). Several rules name no
source, so "every rule cites" is wrong.

**2. `docs/lab/production-strategy.md`**

```text
OLD: set by role and not by PROGRAM;
NEW: set by role in that pilot. Since MG-618 the range comes from PROGRAM when it is a listed instrument of the role, else from the role;
```

```text
OLD: `analyze` reads only the first LEAD track (EP-20).
NEW: At the time of the pilot `analyze` read only the first LEAD track (EP-20); since MG-617 it merges them.
```

Why: read at main, `analysis.cpp:32-41` takes the range from PROGRAM when the role has that instrument; MG-617 and MG-618 passed.

## The eleven rows of `docs/lab/paper/findings-backlog.md`

Only the last column changes. Two rows differ from what `container-items-1223.md` says:
- **Row 90** (blind pair count): MG-1102 passed without such a mode. The row is over because the trigger rule that needed it is not used
  (line 801 of the same file).
- **Row 107** (Claude from the command line) is no longer refused everywhere. `midigenesis_ws factory run` starts Claude Code (MG-3656),
  and `critique` can use local Qwen (MG-1459). The other `studio` commands still refuse (`studio_provider.cpp:317-323`, read).

```text
OLD: | 23 | i43637 | Bundle FluidSynth with the product | rights to bundle are unstudied; deferred to a rights study after X06 | research steering review s6 (steer13), 2026-12-10 | open: new item |
NEW: | 23 | i43637 | Bundle FluidSynth with the product | rights to bundle are unstudied; deferred to a rights study after X06 | research steering review s6 (steer13), 2026-12-10 | superseded: the release must not bundle it (MG-1449, pending); licence entries are done (MG-1738) |
```

```text
OLD: | 28 | i42527 (+1) | Replicate the study pairs at 0 USD on local Qwen as a labelled side table | arms became GEN vs P+; the side table sits outside the 400, H1 and the primary; "the owner may restore it" | owner arm choice 2026-12-10 17:50 (part-1-design-v6.5.md:593-595) | open: owner |
NEW: | 28 | i42527 (+1) | Replicate the study pairs at 0 USD on local Qwen as a labelled side table | arms became GEN vs P+; the side table sits outside the 400, H1 and the primary; "the owner may restore it" | owner arm choice 2026-12-10 17:50 (part-1-design-v6.5.md:593-595) | parked: local Qwen in later paid studies is RP-346; the study is parked (RP-190) |
```

```text
OLD: | 29 | i42731 | Registration-draft consistency review listing six contradictions | reason not stated in the row; b141 section 14 lists the contradictions but no resolution | research (registration drafts) | open: new item |
NEW: | 29 | i42731 | Registration-draft consistency review listing six contradictions | reason not stated in the row; b141 section 14 lists the contradictions but no resolution | research (registration drafts) | parked: with the study (RP-190) |
```

```text
OLD: | 30 | i42850 | Two later methods papers (paid-experiment governance; metric construct validity) | no results yet to justify separate papers; a separate publication decision | research input to the owner (b70 section 7), 2026-12-10 | open: owner |
NEW: | 30 | i42850 | Two later methods papers (paid-experiment governance; metric construct validity) | no results yet to justify separate papers; a separate publication decision | research input to the owner (b70 section 7), 2026-12-10 | parked: owner, no publication planning until after the 400 USD study (RP-487) |
```

```text
OLD: | 41 | i11117 | Owner-chosen uniform fallback making the copy-overlap check descriptive for every cell | reason not stated; the fallback record is a template with "state: open" | owner choice named in the row; q9-fallback-record.md:1 is still open | open: owner |
NEW: | 41 | i11117 | Owner-chosen uniform fallback making the copy-overlap check descriptive for every cell | reason not stated; the fallback record is a template with "state: open" | owner choice named in the row; q9-fallback-record.md:1 is still open | parked: with the study (RP-190) |
```

```text
OLD: | 64 | i4170 | Key-estimate 'as' profile with verified values (MG-876) | deferred, not rejected: "Defer past Cycle 6" | owner, amendment window 2026-12-06b (paper-code-mismatches.md:211-213) | open: new item |
NEW: | 64 | i4170 | Key-estimate 'as' profile with verified values (MG-876) | deferred, not rejected: "Defer past Cycle 6" | owner, amendment window 2026-12-06b (paper-code-mismatches.md:211-213) | parked: MG-876 is blocked; `as` stays refused (RP-452) |
```

```text
OLD: | 89 | i7018 (+1) | Submission tasks and author decisions (venue, AI statement, authors, URL) | venue, authors and AI statement are not decided ("not filled") | paper scope (scope.md:47-55; reviews.md:1137-1148) | open: owner |
NEW: | 89 | i7018 (+1) | Submission tasks and author decisions (venue, AI statement, authors, URL) | venue, authors and AI statement are not decided ("not filled") | paper scope (scope.md:47-55; reviews.md:1137-1148) | parked: owner, no publication planning until after the 400 USD study (RP-487) |
```

```text
OLD: | 90 | i7083 | Blind pair-count mode printing only discordant count and n_pairs | superseded by MG-1102, but the study-400 funding text still asks for it | findings-backlog.md:762-782 (FB-078) | open: new item |
NEW: | 90 | i7083 | Blind pair-count mode printing only discordant count and n_pairs | superseded by MG-1102, but the study-400 funding text still asks for it | findings-backlog.md:762-782 (FB-078) | superseded: the trigger rule that needed it is not used (section 12, FB-078) |
```

```text
OLD: | 93 | i7232 (+1) | One frozen build and one funded key per study, every row funded at worst case | parked pending an owner funding decision for a confirmatory study | research (rc1-limitations-draft.md:140-141, 171-173) | open: owner |
NEW: | 93 | i7232 (+1) | One frozen build and one funded key per study, every row funded at worst case | parked pending an owner funding decision for a confirmatory study | research (rc1-limitations-draft.md:140-141, 171-173) | parked: with the study (RP-190) |
```

```text
OLD: | 101 | i7631 | CLEAN-10 concise venue manuscript plus supplement | marked "Later", not done; a venue manuscript waits on the venue decision | CLEAN plan (reviews.md:808) | open: owner |
NEW: | 101 | i7631 | CLEAN-10 concise venue manuscript plus supplement | marked "Later", not done; a venue manuscript waits on the venue decision | CLEAN plan (reviews.md:808) | parked: owner, no publication planning until after the 400 USD study (RP-487) |
```

```text
OLD: | 107 | i40502 (+1) | Real Claude or local Qwen from the command line | remote providers stay GUI-only (provider.unavailable_in_cli) | CLI parity map, "divergent" (parity-map.json:116-135) | open: owner |
NEW: | 107 | i40502 (+1) | Real Claude or local Qwen from the command line | remote providers stay GUI-only (provider.unavailable_in_cli) | CLI parity map, "divergent" (parity-map.json:116-135) | done later in part: song batches through Claude Code (MG-3656), critique on local Qwen (MG-1459); other `studio` commands still refuse |
```

## Where each rule of the songwriter guide comes from

Read in the guide, `engine-cookbook.md`, `params/REPORT.md`, `songs2/NOTES.md` and the trial record inside the guide. "None" means that the
guide gives no source and I found none in these files; it does not mean that the rule is wrong.

| Rule | Source |
|---|---|
| Sections of at least 8 bars | None; the 5-bar limit of `af_*` engines: `engine-cookbook.md:35` |
| 4-bar harmony loops; section length a multiple | None for 4 bars; for the multiple: trial record, point 2 |
| What ENERGY, TENSION, CADENCE, DEVELOPMENT, VARIATION and VOICING do | `docs/mgl/grammar.md`, no trial |
| The lead engine matters most | `engine-cookbook.md:31` |
| Theme as long as the loop; 49% | Trial record, point 2 |
| Chord tones on strong beats, steps between | Trial record, point 1 |
| 60-75% steps; chorus peak above the verse | Marked in the guide as untested rules of thumb; the band is the target of `params/REPORT.md:23` |
| Every bar sums to the metre | Grammar |
| Preferred phrase and motif engines | `engine-cookbook.md:31-34` and its lead rows |
| Always set REGISTER; `contour_arch` 36-96 | Trial record, point 4 |
| Motif engines ignore chords, 43-60% | `params/REPORT.md:31-52` |
| `search_cadence_target` with the given settings | `params/REPORT.md:63-66` |
| Repetition scores high, check variety | `engine-cookbook.md:27` |
| Registers for the whole mix | Trial record, point 3; `songs2/NOTES.md` |
| Smallest ranges of engine groups | Trial record, point 3; `songs2/NOTES.md:44` |
| Range check from PROGRAM or role | Code, MG-618 |
| All lead tracks merged | Code, MG-617 |
| Mute drums in intros, change the groove | None; marked as untested |
| Engines to avoid | `engine-cookbook.md:35-38` |
| Measurement traps | Code of the named metrics; `main.cpp` lines hold at 3190b5597, not at main |
| Tips of the last section | Each names its run record |

## Memory notes to merge (RP-761)

Read from the index only. One note per line can stay, the others can go: `two-lanes-parallel` (listed twice); `overnight-no-prompts`,
`overnight-no-prompts-1210`, `overnight-autonomy-dec10`; `token-budget-5h-limit`, `token-budget-5h-window`; `round8-merge-after-evidence`,
`round8-merge-after-experiments`; `rc1-exploratory-dec9`, `rc1-exploratory-then-400-study`, `rc1-exploratory-round8-budgets`;
`pm-never-does-engineering`, `pm-no-engineering`; `pm-orchestrates-freeze-steer10`, `pm-orchestrates-steering`,
`freeze-transition-pm-orchestrates`; `keep-paid-lanes-moving`, `keep-keys-moving`; `round6-spend-cap`, `round6-paid-cap`,
`round6-spend-cap-multikey`; `api-budget-1000-dec7`, `api-budget-1000-dec13`; `experiment-songs-kept`, `keep-experiment-midi`;
`lab-pdf-flat-folder`, `pdf-folder-flat`; `industrial-metal-lane`, `industrial-metal-songs`; `music-lead-role`,
`music-session-owns-daw`; `verify-redteam-followthrough`, `redteam-followthrough-pm`. Compare the texts before deleting: I did not open them.

## Method check: the opposite argued for five items

Drawn with seed 1223: RP-761, 591, 702, 671, 417.

| Item | The opposite, argued | Result |
|---|---|---|
| RP-761 | "Finished: the closeout is signed, so remove the worktrees and close." The sign-off is there, but XC-37 was later changed to "until reproduction is reviewed", and two of three systems are owed | Verdict stays |
| RP-591 | "Finished: all three flags can be shown today." They can, but two come from separate checks that nobody is forced to run, and nothing checks wording proposals | Verdict stays |
| RP-702 | "Not finished: two asks are not built." The acceptance asks for an id or a ruling per ask, not for the build | Verdict stays |
| RP-671 | "Finished: roles and songs already carry the mark." The acceptance says sections; a word search in the code found no such field | Verdict stays |
| RP-417 | "Not finished: the 2026-12-11 closeout page says that a second person's check of later lines is owed." That is another requirement; the acceptance asks what the reports show. The complete-block count is given where a design has blocks (T2), not for every lane | Verdict stays, with this note |

Because of this check I opened `rp031-report-v2.md`, which I had not read before judging RP-417.

## Outcome lines for the ledger

- RP-189: finished for research; main lacks a disposition for 2 files; correct 19 to 22; recount is MG-1126 (small-remainders-1223.md)
- RP-221: waits for MG-4163. RP-323: waits for MG-1099, MG-1121. RP-725: waits for MG-1842, MG-1755
- RP-224: rest closed as not worth it, two statements corrected (after the texts are applied)
- RP-269, 417, 419, 489, 490, 702, 751: finished, evidence in small-remainders-1223.md
- RP-415, 424, 494, 671: waits; tasks A, B, C, D
- RP-486: finished; new four-lens review rejected with reason; guide sources listed
- RP-502: finished for research; MG-4183, 4184, 4185. RP-591: waits for MG-3446, MG-3447; interim checks run clean
- RP-735: tool made; licence notes to one new item. RP-761: memory notes (lead); worktrees after the reproduction

## Not checked

- No build, no product run, no web search. Statements about the product are read from the code at c5a5429958.
- The 70 places that `code_lines.py` marks "look" were not read again here.
- The texts of the memory notes and the second-person check of the lane closeouts.
- Whether engineering changed an id after the ledger copy of 06:52 today.

## Second reading by the research lead (2026-12-23, 08:59 EST)

- **Applied:** the eight sentences in the two guides and the eleven rows of the backlog.
- **Decided:** RP-224's rest is closed: dated records cited by line number gain little from a rewrite. RP-486 is closed without another four-lens review: both papers were read from start to end again today (`fresh-read-1223.md`).
- **Repeated by me:** that `integrate.py` changes no file on the unchanged tree (RP-269). The other checks were read, not repeated.
- **RP-735:** the licence notes are the new item RP-791. **RP-415:** the three published worked examples stay research's part.
- Tasks A to D go to engineering.

Engineering ids (lead, 2026-12-23, in the ledger after the gate): A in MG-1914 and MG-1915, B is MG-4388, C in MG-2751, D in MG-2187 AC-3.
