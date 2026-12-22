# Loop e: does the song do what was asked?

Fifteen ledger items, checked on 2026-12-22 against origin/main 39b9708eaf. Everything about the code is by reading;
nothing was built, run or sent. One result per item is in `rp-loop-e.tsv`: 3 met, 2 covered, 1 duplicate, 5 needs-run,
4 needs-engineering.

## Real gaps, most important first

1. **A sharp key is read as an arpeggio request.** `src/ai/ai.cpp:762-763` looks for instrument words anywhere in the
   text, and the list at `:878-885` holds "arp". "C sharp minor" contains it. An arpeggio part is added, and preset
   parts other than drums, bass, lead and pad are dropped (`:887-896`), so
   the jazz preset loses its piano (`src/generators/song.cpp:62`). The read-back then calls it "stated".
   In the same way "leading" asks for a lead. (RP-733)
2. **The AI plan can change a key written in the text, without notice.** `src/orchestration/llm_song_plan.cpp:716`
   copies the plan's key into the brief when the key field is empty; only tempo and metre are compared (`:718-740`).
   Nothing reads the key, length or genre from the prose on this route (`src/composer/brief.cpp:635-651`). (RP-663)
3. **The finished song is not checked against the request.** `checkRequestedForm`
   (`src/analysis/adherence/adherence_instrument.cpp:596`) and `checkBriefForm` (`brief_form.cpp:110`) are called only
   by tests. The first would also pass VERSE, VERSE, VERSE for VERSE, CHORUS, VERSE when the bars agree, because the
   label is shown but never judged (`:186-203`, `:466-484`). (RP-514, RP-678)
4. **Genre is always "not checked"** in the plan report (`src/orchestration/plan_report.cpp:225`), and an instrument
   nobody asked for gets no row (`:208-212`). (RP-663, RP-678)
5. **"1/8 hats" is read as the metre 1/8** (`src/ai/ai.cpp:743`). Length in bars, section names and "three-four" are
   not read at all. (RP-733, RP-409)

## Engineering tasks

**T1. Check the finished song (RP-514, RP-636, RP-678).** After `studio song create` and `compose` end, call
`checkRequestedForm` and put its result in the record and the output. Compare section labels as well as bars; add
metre, key and roles. Give each request one state (not attempted, attempted, committed, verified) and one joint
verdict. Labels are now reported but not judged, so version the verdict and leave recorded reports as they are.
*Acceptance:* a full song is complete; a song of equal length with its chorus replaced by a verse is incomplete and
names the chorus; a stopped run is "not checked"; three of four fields right is not a joint pass. *Planted failure:* the
present rule, count and bars only, must fail the chorus case. Nearest open ids: MG-2649, MG-2001, MG-1882.

**T2. Compare every stated field with the AI plan (RP-663, RP-678).** In `toPlanBrief`, read key and length from the
prose with the parser the offline route uses. In `llm_song_plan.cpp:716`, adopt the plan's key only when neither the
field nor the text states one; otherwise report a difference, as for tempo. In `planTranslation`, compare GENRE when
the plan states it, and list tracks that no request explains as "added by the plan". *Acceptance:* a brief text "in D
minor, 90 seconds, jazz" with a plan in C major, 180 seconds and GENRE techno shows three changed rows and keeps the
brief's key. *Planted failure:* today's key line must fail the test. A brief without a key still takes the plan's key
and says so. Could go under MG-2642.

**T3. Read words, not letters (RP-733).** In `compilePrompt` and the read-back (`src/ai/brief_readback.cpp:116-120`),
match instrument words as whole words, with plural forms. Refuse a metre whose upper number is 0, and do not read "1/8"
or "1/16" as a metre when a note word follows (note, hat, bass line). Keep the old reading for replayed briefs, since
stored prompts must give the same song. *Acceptance:* "jazz in C sharp minor" and "jazz in D minor" get the same parts;
"arp in C sharp minor" gets an arpeggio; "guitars" still gives a guitar; "techno with 1/16 hats" stays in 4/4; "in
6/8" is 6/8. *Planted failure:* the present substring match must fail the first case. No MG id was found.

## Run protocols

These are proposals. They are offline and cost nothing. R2 to R4 must have their texts, edits and rules committed before
the first command. None may use sealed data. All use one named build.

**R1, RP-215.** Use `after-t6/rp215-declared-realised-structure.md` with its scope and deviation files unchanged:
planted cases first, then the four development plans at seed 7301, tolerances and pass rule as written there.

**R2, RP-409.** Write 60 new texts, ten for each of six classes: ellipsis, bars instead of minutes, "about three
minutes", metaphor, metre in words, negation ("no drums"). Each has one hand-written target. Add ten plain texts as a
control. Command, 70 times: `midigenesis generate --prompt TEXT --read-back --json --seed 1`. Count right, wrong and
default per class, with a Wilson interval. *Valid run:* at least 9 of 10 controls are right, and ten copies given a
wrong target are all counted wrong. *Pass rule per class:* 9 of 10 right; anything less is listed as not supported.

**R3, RP-501.** 24 keys (12 tonics, major and minor), five presets named in advance, seeds 11 and 12: 240 songs.
Commands: `midigenesis generate --preset P --key K --seed S --bars 32 --out F`, then
`midigenesis_ws studio theory key --input F --mode notes_only --json`. Report the share that disagrees with the
requested key, by preset and mode, with a bootstrap clustered by the 120 preset and key pairs. Read tempo and metre with
the independent tempo-map reader; these must agree every time. *Valid run:* the same songs compared with a key one
semitone away agree in none of the cases where the true key agreed. *Pass rule:* lower interval end at least 0.90;
otherwise print the error beside every key result. A disagreement may be the song's fault and not the estimator's, so
each one is also read with the independent theory oracle.

**R4, RP-502 and RP-606.** The four plans in `tests/fixtures/album/`, seeds 1 to 5, editing only the first section of
TYPE VERSE.
(a) length 4, 8, 12 and 16 bars: 80 songs. (b) TENSION 0.1, 0.3, 0.5, 0.7, 0.9 with ENERGY 0.2, 0.5, 0.8: 300 songs.
Command: `midigenesis mgl compile PLAN --seed N --out F`. Measure onsets per bar, mean velocity and mean pitch in that
section. *Pass rule:* bars come out exactly as asked; for each ENERGY level, the rank correlation of TENSION with a
sum of the three standardised measures is at least 0.7 in every plan (the limit of `core.r6_tension_realised`); the
step from lowest to highest exceeds the standard deviation over seeds; in (b) the bars outside the section are
unchanged. *Valid run:* shuffled TENSION labels fail the rank rule, and one planted note outside the section is found.
Any pair not in the grid is reported as unknown.

## Notes on single items

- RP-606 asks that a tension edit leaves the note count unchanged. TENSION now changes density by design
  (`src/mgl/compiler.cpp:831-832`), so that clause needs new wording.
- RP-747: the cell-isolation test exists, but its id MG-3436 is still pending in the ledger.
- The paper's rows for E42, E52 and E65 agree with their recorded results. No error was found there.

## Not checked

- No test was run, so "met" means that the test exists and its text covers the case.
- "No MG id found" rests on word searches of the ledger.
- RP-476: snapping a whole motif statement. RP-514: restart from a chosen step. RP-678: bar count for "75/150 BPM" and
  seed replay. RP-747: activity per section against a human reference, and agreement of all role-range tables.
- The studio's desktop screens were not read; the findings are for the command line and the shared library.
