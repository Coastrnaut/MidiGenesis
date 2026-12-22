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
