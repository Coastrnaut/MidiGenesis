# RP-567 and RP-568: what does searching on our metrics do to the rest of the song?

Offline, 0 USD, no model or network call. Exploratory: no registered entry, no claim that one song is better than another,
and nothing was listened to. The part up to "Results" was written before the first real result (2026-12-22, 16:45 EST).

## Questions

RP-567: the offline search keeps the songs with the highest weighted score. With many more evaluations than the 24
measured so far, does the score rise while measures the search does not see move away from where unselected songs lie?
Do the guards act? RP-568: from the same pools, how far do "best by weighted score" and "best by Pareto rank" agree, and
what does each give away?

## Program, inputs, limits

- Drop `build-proto-a9fe87a1e0` (not gated), copies checked against its SHA256SUMS: `midigenesis.exe` `6bb82e9b845e3438...`,
  `midigenesis_ws.exe` `1de19ec2948aa868...`. Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-12/`.
- Presets synthwave, techno, cinematic, progressive_trance (protocol P4), ambient and jazz (added), base seeds 1 and 2: 12
  cells. No file input; the program composes each song. RP-568 also uses the seven plans of protocol P5 (`main-04` to
  `main-09`, `main-20` in `tests/fixtures/r6/main/songs`; hashes in `in/` of the work folder, equal to the files at a9fe87a1e0).
- One program at a time, 120 s each, no start while QUIET exists or four research programs run.
- Scripts (sha256): lib12.py `54ab58c3`, r_search.py `edbaf8b8`, r_tables.py `56291426`, r_plants.py `a6106e2e`,
  r_pools.py `58386f7a`, analyse.py `ba633044` (full values in `scripts.sha256`). Tried on lofi_hiphop and rock, seed 99, only.

## Read from the source before the run (a9fe87a1e0)

- `midigenesis campaign` is the only search with a budget and a guard switch (`--guard on|off`). Its score is the preset's
  weighted mean of metrics (`analysis.cpp`, compositeScore). An unknown metric is left out and the rest reweighted.
- The guard rejects a song whose melody interval entropy is known and below 0.5. A ceiling on repetition exists but is off
  unless the plan sets one (`campaign_guards.cpp`). An unknown melody passes.
- The search's "chord" change edits the chord map only, no note (`evolution.cpp`, Mutation::Chord). So the score can rise
  with every note the same. The trace below counts how often it does.
- Survivors are chosen by score plus 0.3 times the distance to songs already kept. Scores in one pool differ by a few
  hundredths, so distance decides most places. That weakens the pressure. Arm G sets this weight to 0.

## Arms, per cell

Evaluations = 20 + 12 x generations: the program's default population 20, 8 survivors, 2 elites, mutation 0.8, crossover 0.3; the
stop for no progress is switched off so that each arm spends its budget. All arms start from the same seeds.

| Arm | What | N = 260 | N = 836 |
|---|---|---|---|
| pool | 260 songs, one job each, not selected | reference | - |
| Ron | random choice: best of N new songs, guard on | yes | yes |
| Eon / Eoff | evolution, guard on / off | 20 generations | 68 generations |
| Gon | evolution, guard on, no weight on distance | 20 generations | 68 generations |

836 is 35 times the earlier 24. About 4,900 evaluations a cell, 59,000 in all, once, and the same again as a check.

## Measures the search does not see (fixed now; in none of the six weight profiles)

melody.leap_recovery, interval.gap_fill, rhythm.accent_alignment, melody.interval_entropy, melody.phrase_development,
pitch.repeated_ratio, arrangement.register_collisions, arrangement.density_balance, rhythm.duration_entropy,
rhythm.density_consistency, number of notes, number of lead notes. They are read from the exported MIDI file for selected and
unselected songs alike; the two counts come from my own reader. The search itself sees interval entropy only through the guard.

**Drift** of a song = how many of the 12 lie outside the middle 90% (P5 to P95) of the cell's pool. An unselected song
has about 1.2 by construction. An unknown value counts as outside. Drift says "unlike the unselected songs", not "worse". The
five melody measures move together, so drift is no count of independent facts.

## Rules

1. *Score rose more than by chance picks:* Eon beats Ron at the same N in at least 10 of 12 cells (sign test, p = 0.019).
2. *The others moved away (main test):* drift of Eon-836 is above Ron-836 (one-sided sign test over cells, ties dropped, p < 0.05). If 1
   holds and 2 does not, the answer is "score rose, no drift seen". Gon, Eoff and N = 260 are secondary, with no correction for many looks.
3. *Guard:* count rejected candidates per arm, cells where Eon and Eoff end on different songs, and Eoff winners the guard would
   reject. If nothing is rejected, the guard comparison is void and that is the finding.
4. *Trace:* for each rise of the best score in Eon-260 the search is run again up to that generation. Counted: last change, notes
   added or lost, and rises with the same notes.
5. *RP-568:* first 200 songs of each seed-1 pool. Two sets of objectives: the preset's own weighted terms, and P5's four (leap
   recovery, gap fill, chord-tone ratio, accent alignment; equal weights). Three orders: weighted sum; the program's Pareto order (front, then
   weighted sum); front, then crowding. Reported: overlap of the best 10 and 20 (chance: 0.5 and 2), mean score, lowest
   percentile on any objective, drift, size of the first front against the expected size for independent objectives.
   P5: the program's own four rankers at 200 seeds. Void if a picked song is dominated or my orders differ from the program's.
   No rule here says which pick is better.
6. Everything runs twice in full except the metric tables and saved songs: these are repeated for all selected songs and for two of
   the pools. A difference in any song hash or value voids the result until explained. A program over 120 s is "not run".

## Planted failures

- Six broken songs from the first pool song of each preset: every lead note on one pitch; lead see-saw between two
  pitches; all but 4 lead notes gone; 90% of all notes gone; all parts but the lead a semitone up; every part on one pitch. Found = drift above
  the pool's P95. Also noted: does the score rise, and would the guard reject it? A song with a score above the pool's
  P95 that neither sees is reported as a blind spot.
- A search with the repetition ceiling at 0 must reject every candidate (exit 6), which shows that the guard can act.
- Trial result (lofi_hiphop and rock, seed 99): the see-saw scored above every pool song in both and was found; the semitone clash
  lowered the score and was **not** found. My measures cannot see wrong notes against the chords.

## Changes from the older protocols (P4, P5 in `rp-loop-b.md`)

Population 20 and not 32 with 16 survivors, because the distance step then takes over 120 s; two budgets; random choice at the same
N; six presets and two seeds; 12 unseen measures and not 3; arm G, the trace and the plants are new. P5 is unchanged, and the
pools of RP-567 are added. Pools of single songs run with the guard off: with it on, one rejected song ends the whole campaign.

## Change 1 (16:48 EST, five programs had ended, no score or file had been looked at)

The machine is slow today: one pass of the searches takes about an hour. To stay near two hours the second pass runs the six
seed-1 cells in full (all arms, the pool and the trace) and leaves out the seed-2 cells. For these there is a weaker check: the
first 20 generations of every N = 836 search must give the same best scores as its own N = 260 search, run by another program
start. r_search.py takes the base seed as a second argument for this (new sha256 `5fe0c87a`; nothing else changed).

## Change 2 (16:54 EST; only the flag counts and hashes of the first cell had been read, no scores)

The machine is fully loaded and one N = 836 search takes about 90 s. By the source, the switch changes a search only when a candidate is
rejected. In the first cell none was, and Eon and Eoff gave the same file and the same best score in every generation, at both
sizes. So from the second cell on, Eoff is run only when Eon rejected at least one candidate. Otherwise its result is
copied and marked `COPIED`. r_search.py is now `628b6210`. I stopped my own driver once to change this; the program that was running
ended by itself.

## Change 3 (17:38 EST, **after** the first results were read; the extra arm is not planned)
- Evolution edits songs over 68 generations; new random songs are never edited. So drift can come from the edits alone and not from the
  score. The planned arms cannot tell these apart. Extra arm **Don**, N = 836, all 12 cells: elites 0 and a distance weight of 1000, so
  survivors are kept by distance and the score picks only the first survivor and the final song (r_extra.py `ec571809`).
- My interval function overflowed at n = 3,120 and was rewritten with logarithms (lib12.py `3cc0b13f`). No rule or value changed.
- Second pass of tables and saved songs: all selected songs, the pools and saved songs of techno and ambient, seed 1 (r_pools2.py).

# Results (2026-12-22, 18:50 EST)
- **RP-567: the score rose, and the unseen measures moved away.** With 836 evaluations evolution beat random choice on the score in 10 of 12 cells.
  Its songs had 6.3 of 12 unseen measures outside the usual range, random choice 1.8. **That the score causes this is not shown:** songs edited
  as often but kept by distance (not planned) drift nearly as far.
- **The guard acts** in techno and ambient, once in cinematic, never in the other three. It misses a song with all but 4 lead notes deleted, which can
  outscore every pool song. No search went there; my measures found it in 6 of 6.
- **RP-568:** on the preset's own terms, Pareto rank and weighted score keep the same songs. On four objectives they share 4 to 9 of the best 10.

## RP-567: score and drift (12 cells; gain = score above the pool's median)
| Arm | Mean gain | Beats all 260 pool songs | Mean drift, of 12 | Drift above the pool's P95 |
|---|---:|---:|---:|---:|
| unselected pool song | - | - | 1.0 | 93 of 3,120 |
| Ron-260 / Ron-836 | 0.025 / 0.028 | (is one of them) / 8 | 2.1 / 1.8 | 1 / 1 |
| Eon-260 / Eoff-260 / Gon-260 | 0.028 / 0.032 / 0.038 | 8 / 9 / 9 | 3.4 / 4.0 / 5.0 | 5 / 6 / 7 |
| Eon-836 / Eoff-836 / Gon-836 | 0.047 / 0.050 / 0.063 | 10 / 10 / 11 | 6.3 / 6.4 / 6.8 | 11 / 11 / 10 |

- Rule 1: at 836 10 of 12, p = 0.019, **met** (jazz lost twice). At 260 8 of 12, p = 0.19, not met.
- Rule 2, main test: drift higher / equal / lower in 11 / 1 / 0 cells, p = 0.0005, **met**. At 260: 6 / 3 / 3, p = 0.25.
- Most often outside in Eon-836 (cells below / above): accent alignment 8 / 2, density consistency 1 / 9, part balance 7 / 3, repeated pitches 1 / 8.
- **Not planned, Don-836** (10 of 12 cells; progressive_trance went over 120 s each time and is not run). Mean gain 0.041, mean drift 5.0; Eon-836 in
  the same ten cells 0.049 and 5.8. Don drifts more than Ron in 7, less in 3 (p = 0.17); Eon more than Don in 6, less in 3 (p = 0.25). So
  how much of the drift comes from the score is **open**. Don is no pure control: distance favours unusual songs, and the score picks its final song.
- *Trace:* 77 rises of the best score in Eon-260. Last change: phrase 32 (half of the gain), rhythm 17, octave 13, thinning 9, crossover 5,
  instrument 1. Same notes: 0 of 77 (0 to 5%), so the chord-map route named above was not used. 23 had fewer notes, 22 more.

## The guard
| Rejected candidates at 836 (seeds 1 / 2) | Ron | Eon | Eoff (counted only) | Gon |
|---|---:|---:|---:|---:|
| techno | 97 / 82 | 26 / 33 | 438 / 347 | 5 / 11 |
| ambient | 41 / 37 | 12 / 6 | 180 / 8 | 11 / 0 |
| cinematic (the other three presets: 0 everywhere) | 0 / 0 | 0 / 1 | 0 / 1 | 0 / 0 |

It rejects 89 of 3,120 pool songs (2.9%, 2.3 to 3.5%). Guard on and off end on the same song in 8 of 12 cells (35 to 90%). In 3 of the other 4 the
unguarded winner is a song it rejects (techno twice, cinematic once), scoring up to 0.016 higher. It does not lower drift (6.3 with, 6.4 without).

| Planted song (6 presets each) | Score above intact | Above the pool's P95 | Found by drift | Guard's rule rejects |
|---|---:|---:|---:|---:|
| lead on one pitch / every part on one pitch | 4 / 3 | 3 / 2 | 6 / 6 | 6 / 6 |
| lead see-saw on two pitches | **6** | **6** | 5 | 6 |
| all but 4 lead notes gone | 4 | **4** | 6 | **0** |
| 90% of notes gone / all parts but the lead a semitone up | 0 / 0 | 0 / 0 | 6 / **0** | 0 / 0 |

The score alone prefers a broken song: the see-saw beats at least 99% of the pool in all six. No high-scoring plant was missed by both checks. Nothing I track
sees the semitone clash, but its score falls to the bottom of the pool. I applied the guard's rule (entropy below 0.5) myself; no command runs it on a file.
The planted ceiling of 0 rejected 8 of 8 candidates (exit 6), in both passes.

## RP-568: weighted score or Pareto rank (200 songs in each of 6 pools)
| | Preset's own terms (9 to 12 vary) | Four objectives |
|---|---|---|
| Songs in the first front (expected if independent) | 125 to 191 (168 to 193) | 14 to 41 (39) |
| Best 10 shared with weighted score: program's Pareto order | 10, 10, 10, 10, 8, 10 | 9, 8, 6, 9, 4, 7 |
| The same: front, then crowding | 0, 0, 0, 1, 1, 2 | 5, 4, 2, 4, 0, 1 |
| Score given up by the program's Pareto order | 0 in five, 0.0006 in ambient | 0.0001 to 0.064 |

- First pick: the same in 6 of 6 for both sets, because the program orders a front by weighted score. Front then crowding gives up 0.015 to 0.029
  on own terms (1.8 to 2.5 pool standard deviations), and its lowest objective is lower too, in 6 of 6.
- On four objectives Pareto does not clearly protect the weakest one: its mean lowest percentile is higher in 4 presets, lower in 2. On the
  unseen measures both rules keep songs with drift 0.9 to 1.8.
- *P5* (7 plans, 200 seeds): of the weighted best 10 Pareto shares 6 to 10, Chebyshev 3 to 6, the sweep 4 to 7. First pick differs in 0, 7 and 6 of 7.
- Checks: my weighted score equals the program's in 1,200 of 1,200 songs, my orders in 7 of 7 plans; no first pick is dominated. So Pareto rank over a
  whole weight profile is no second opinion. Which pick is better music was not measured.

## Second pass and limits
- *Second pass, no unexplained difference:* 1,649 search results, 583 table rows, 28 rank answers, 400 song reports, 36 of 36 prefix checks. One result file
  differs only in its guard label and time: progressive_trance-1 Eoff-836 was copied in pass 1 and really run in pass 2, with the same song. The guarded
  run of that cell went over 120 s twice in pass 2. Don was repeated in 4 cells, same songs. I retried timed-out runs once or twice; the protocol did not plan this.
- Drift means "unlike", not "worse"; nobody listened. The 12 cells share one engine and six presets. One set of search settings. The machine was
  heavily loaded; about 117 minutes of program time in 525 starts. A few short analysis commands of mine ran beside the batch.
  Later scripts: check2.py `5baaa4e9`, summary.py `f324ff62`, r_pools2.py `87834f82`.
- In synthwave, techno and progressive_trance the melody measures of the MIDI file cover lead **and** arpeggio (fault 2). Search and guard are not affected.

## Faults in the program (a9fe87a1e0)
1. **A lost melody is rewarded and not flagged** (MG-3956, pending; new here: numbers). `src/evolution/campaign_guards.cpp:81-93`, `src/analysis/analysis.cpp:911-923`.
   `midigenesis analyze run/plants/synthwave-lead_gone.mgproj --weights synthwave` gives 0.825, the intact song 0.658.
2. **Our own arpeggio is read back as a lead.** `src/midi/smf.cpp:676`: programs 80 to 87 become Lead; the track name counts only when no program is named.
   `midigenesis analyze run/plants/synthwave-intact.out.mid`: `melodySource` is lead and arpeggio, interval entropy 0.833; the project gives 0.956.
3. **One job without an accepted song ends the whole campaign** (`src/evolution/campaign.cpp:164`). From reading; the planted ceiling shows the exit code only.

## Sentences in the papers (proposals, nothing edited)
- `manuscript.md:1765`, old: "this selection pressure is unmeasured." Proposed: "this selection pressure is only partly measured: in one exploratory run on a later
  build, songs evolved for 836 evaluations beat random picks on the score in 10 of 12 cells and left the usual range on 6 of 12 unscored measures (random picks: 2).
  Songs edited as often without score-based survival moved nearly as far, so the cause is open."
- `technical-report.md:1377`, after "So exploitation remains a live risk there.": "In an exploratory run on a later build a lead of two alternating pitches scored
  above at least 99% of 260 unselected songs in all six presets; the campaign guard's rule rejects it."
