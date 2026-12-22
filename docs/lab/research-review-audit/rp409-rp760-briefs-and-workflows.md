# Does the program understand briefs and the ways musicians work? (RP-409, RP-760)

Protocol written 2026-12-22, 16:40 EST, before any phrasing of the list and before the test fragment were given to the
program. Until then only made-up texts and another fragment were used. Everything is exploratory: no registered entry, no
song is called better than another, nothing was listened to. Results are added below; no rule changes after a result.

## Protocol

**Program.** The read-only drop `build-proto-a9fe87a1e0`, copied and checked against its sums: `midigenesis.exe`
6bb82e9b845e3438, `midigenesis_ws.exe` 1de19ec2948aa868 (first 16 digits of the sha256). One program at a time, 120 s limit,
no batch while the QUIET file exists or four research programs run. No model, network or audio.

**Scripts** in `C:/GIT/MidiGenesis-tmp/research-r/runs-13/scripts/` (first 16 digits): `phrases.py` 3a3e04f6537b63ea, `read.py`
cfadb1af9691cb1c, `score.py` a28d2ce3b5179a5e, `scenarios.py` 882393b5e1b8a955, `common.py` 690dd5aff2b81c79, `writer.py`
c2757e756ef744ff. Every command line is kept in `commands.jsonl` there.

### RP-409: how many stated values are read?

**Input.** `rp409-phrasings.tsv` beside this page (sha256 19375c6ce1cf6f82…): 150 new texts, 15 classes of 10, 465 stated values. I
wrote them by hand. No recorded or sealed brief was read. I had read the parser's code before, and several classes hold words
that I expected to mislead it. So a share describes these 150 texts, not what people write.

**Two offline routes, seed 1.**
1. *Request line:* `midigenesis generate --prompt TEXT --read-back --json`. It names each field, its value and whether it was
   stated or a default. The same text is then made into a song; tempo, metre and length of that file, read by my own MIDI
   reader, must agree with the read-back.
2. *Brief to plan:* `midigenesis_ws studio song create --brief FILE --until generate --lane offline --plan-out PLAN`, where the
   brief holds only the text. This is the studio's song flow without a model.

**Verdict per stated value on route 1.**

| Verdict | Meaning |
|---|---|
| right | the program says that it read the value, and it is the one stated |
| wrong | it says that it read a value, and it is another one; or a part that was refused is taken as asked for |
| missed | it uses a default. "Named" when a word of the value is in its list of unresolved words |
| read in | a field or part that the text does not state, but the program says it does. Counted beside the others, and as serious as wrong |

A tempo in words is right inside a wide usual range (slow up to 90, fast from 130, and so on; see the list). A length in minutes
is right within one bar. A part that must be left out counts as right when it is absent, for whatever reason. The form can
never be "right", because the read-back never says that it read one; a form that fits by default is counted apart. Mood is
not scored: the read-back does not show it.

**Route 2** gives no source, so I count only whether the plan agrees with the stated value. The plan of a neutral text
("Please write a song.") is the baseline: what agrees with that plan anyway is no sign of reading.

**Plan constructs.** 66 constructs of the plan language, a fixed list from `docs/mgl/grammar/mgl-1.ebnf` of this build, are
looked for in the 150 plans. Result: in how many plans each one occurs.

**Planted failures.** Six rows with a value noted wrong on purpose must each come out as "wrong", and one text with nothing
noted must show its style and its guitar as "read in". All values of the ten plain texts, shifted, must give no "right".

**Pass rule per class** (from `rp-loop-e.md`): at least 9 of 10 texts with every value right and nothing read in. Any class below
that is listed as not supported. *Valid run:* the planted rows are caught and at least 9 of 10 plain texts are fully right;
if not, the classes are still reported and the plain texts are named as part of the finding.

### RP-760: a musician's own fragment

One hand-made song of eight bars, 92 BPM, melody and bass, with one note outside the scale (bar 3) and one late note (bar 7), brought in
as a MIDI file with estimated chords. "My bar" is bar 5.

| Scenario | Pass when |
|---|---|
| 1 five versions of my melody bar (`studio part alternatives`) | five, at least two different, nothing outside the bar changed |
| 1b the same for the bass bar | at least two different |
| 2 my two odd notes | unchanged in all versions |
| 3 seeds | same seed gives the same versions, another seed others |
| 4 compare without names before choosing (`listen package`, MIDI files in place of audio) | no file or sheet tells the version; a key inside the folder is refused |
| 5 take one version (`proposals accept`) | that bar and nothing else is new |
| 6 go back (`revision restore`) | the fragment is back, same hash |
| 7 a chord moves under a waiting bass version (`proposals check`) | no longer "current" or "fits", and the bar is named. Control: a part name changes, and it still fits |
| 8 new bass versions after that | all start on a tone of the new chord (the old and new chord share none) |
| 9 take one part, or one bar, of an idea on another branch (`merge`) | only that arrives |
| 10 scenario 1 and 5 on a song made from a plan | accepted. Known gap MG-4112. 10b: the same after one hand edit |

Planted: one loudness changed outside the bar must be found. Seen on the other fragment: 1b, 10 fail, the rest pass.

**Not run here, needs the studio window:** A/B keeps the place and the play state; preview against use; name of the local
model; Save As; export dialogs; theme. The older protocol's window tests are not run (command line only). Novice against expert
use is not proposed (no participant study).

### Checks and changes for both

Everything runs twice in new folders. Read-backs, plans, song hashes and scenario facts must be the same (ids and clock times
apart). A difference voids the result until it is explained. Shares get exact 95% intervals (Clopper-Pearson).
Changes from the older protocols: 15 classes instead of 7; exact instead of Wilson intervals; wrong and missed kept apart; the
song file checked against the read-back; the second route and the constructs added; scenarios 1b to 6 and 8 to 10 added.

## Results (runs 16:41 to 16:55 EST, written 16:56 EST)

Both runs gave the same read-backs, plans, song hashes and scenario facts. About 1,800 program starts with the trials, none timed out. The planted rows
were caught: 6 of 6 wrong, the style and guitar read in, and all 38 shifted plain values wrong. So the run is valid.

### RP-409: 1 of 15 classes is supported

| Class (10 texts) | Right | Wrong | Missed | Read in | Texts fully right |
|---|---|---|---|---|---|
| plain | 42 | 0 | 0 | 0 | **10** |
| key spellings | 19 | 1 | 0 | 1 | 8 |
| rough length | 25 | 0 | 5 | 0 | 5 |
| story with other numbers | 27 | 4 | 1 | 0 | 5 |
| tempo in words | 24 | 6 | 0 | 0 | 4 |
| metaphor | 19 | 0 | 0 | 7 | 3 |
| numbers in words | 22 | 4 | 5 | 2 | 3 |
| loose typing | 19 | 0 | 12 | 0 | 3 |
| metre in words | 26 | 0 | 8 | 0 | 2 |
| change of mind | 14 | 10 | 0 | 0 | 1 |
| other instrument names | 25 | 0 | 12 | 0 | 1 |
| negation | 23 | 10 | 0 | 0 | 0 |
| ellipsis | 26 | 0 | 11 | 0 | 0 |
| length in bars | 25 | 0 | 10 | 0 | 0 |
| form | 20 | 0 | 10 | 0 | 0 |
| **all, 465 values** | **356** (76.6%, 72.4 to 80.3) | **35** (7.5%, 5.3 to 10.3) | **74** (15.9%, 12.7 to 19.6) | 10 | 45 of 150 |

Exact 95% intervals; values within a text are related, so the true uncertainty is larger. 10 of 10 texts means 69 to 100%, 0 of 10
means 0 to 31%. One row per value is in `rp409-results.tsv`.

**Missed is mostly said.** For 72 of 74 missed values a word of the value is listed as unresolved. The two silent ones are the
lengths "2:30" and "1:45". 17 of the 74 fit by default. **Wrong is not said in the read-back.** The read-back shows it as stated or as
inferred, with the words it used.

**All 35 wrong values** (stated, then what the program took):
- *A refusal read as a wish, 7:* without drums (twice), bass, piano, strings, guitar, lead: the part is there each time.
- *A refused style or metre taken, 3:* "anything but techno: a funk tune" gives techno; "not a waltz. A pop ballad" gives folk waltz; "not in
  4/4 but in 3/4" gives 4/4.
- *The first value wins over the correction, 10 in 9 texts:* 126 → 120 BPM; E minor → C minor; 4 → 3 minutes; D minor → D major; funk at 102
  → jazz at 150; 6/8 → 3/4; 110 → 140 BPM; B flat → F major; 7 → 5 minutes. In the story class also 90 seconds → 4 minutes and 118 → 128 BPM.
- *Half a number, 4:* "a hundred and twenty-four BPM" → 24, raised to 40; "one forty" → 40; "one eighty" → 80; "one seventy-four" → 74.
- *Another number taken as the metre, 2:* "1/16 hats ... 4/4" → 1/16; "3/4 length coat ... 4/4" → 3/4.
- *Tempo word outside its usual range, 6:* slow pop 96; adagio, andante and largo without a style 128; presto (classical) 120; moderate jazz 140.
- *Key sign, 1:* "F♯ minor" → F major.

**All 10 things read in:** "leads", "house" (a building), "brass" (a colour), "padded", "keys" (of a flat), "drumming" and "strings of light" are each
taken as a wish for a part or a style; "Jazz in C sharp minor" asks for an arpeggio; "Drum and bass" also counts as asking for both parts (harmless).

**The song file.** Tempo and metre agree with the read-back in 150 of 150. The length check failed for 11: ten songs in the techno style fall silent for the
last 3 of 72 bars, and one progressive rock song for its whole 8-bar outro. My limit was 2 bars. The files are not shorter than
announced; they end in silence.

**Route 2, brief to plan.** It never says which words it did not use (0 of 154 with a warning). Agreement, beside the neutral plan:

| | Tempo | Key | Style | Metre | With a part | Without a part | Length | Form |
|---|---|---|---|---|---|---|---|---|
| Plan agrees | 59 of 86 | 119 of 125 | 125 of 132 | 11 of 24 | 20 of 38 | 3 of 7 | 2 of 43 | 0 of 10 |
| Neutral plan agrees | 3 | 13 | 8 | 7 | 14 | 3 | 2 | 0 |

**All 150 plans have the same form:** intro 4, verse 4, chorus 8, outro 4 bars. No stated length in the text ever changes it.

**Constructs: 21 of 66 are used, 45 never.** In every plan: title, key, tempo, metre, sections with type, energy, tension and harmony,
themes with motif and rhythm, tracks with engine and role. In some: cadence (145 plans), a theme on a track and its
sections (125), a muted section (81). Never, among others: FOLLOW, REGISTER, VARIATION, DENSITY, PARAM, INSTRUMENT, VOICING, MODULATE, PHRASE,
theme development or transform, energy ramps, endings, a second tempo or metre, PATCH. There are 6 different sets of constructs. So a
person who only uses this route never sees most of the language.

### RP-760: 11 of 13 checks pass, 2 gaps

Dated record: 2026-12-22, 16:45 and again at about 16:50 EST, build a9fe87a1e0. The planted change was found.
- **Pass:** 1 (five different versions, 6 to 8 notes against my 4), 2, 3, 4, 5, 6, 7 with its control, 8, 9 and 10b.
- **Gap 1b.** The bass bar gives one version instead of five. The program says so and advises another engine; that helps with 2 of 14 bass
  engines (extra look): `studio part alternatives --track 34 --start-bar 4 --end-bar 5 --n 5 --seed 1`.
- **Gap 10, known as MG-4112.** On a song made from a plan the version is made, then `studio proposals accept ID --base HEAD` ends with exit
  7, `ws.merge.conflicts`. After one hand edit, which detaches the plan, it is accepted.
- **Small things seen.** After one version is taken, the other four are "stale", so a second one cannot simply be taken after it. With
  only two versions, `listen package` refuses its own default number of repeats (`pref.loop.repeats`).
- The window scenarios in the protocol were **not run**.

### Extra looks, not planned

- `generate --prompt` prints more than the read-back: "several tempi stated; using the first", and the same for keys. For two lengths, metres or styles
  it says nothing, and a refused part is only seen as the unresolved word "no" or "without".
- **The style field of a brief accepts 10 of the 59 styles.** `{"genre": "rock"}` is refused as "not a known genre profile", while
  the result of the same command lists rock as available. The prose word "rock" works.
- The length field works: 30 to 420 seconds gave plans of 32 to 424 seconds, with up to 9 sections. Only the text is not read for length.

### Product faults (line numbers of a9fe87a1e0; read, not run, on main baab51ea05)

| Fault | Where | On main |
|---|---|---|
| "one forty BPM" is 40 | `src/ai/ai.cpp:538-545` | the same code |
| the first tempo, key, metre or length wins; negation is not known | `ai.cpp:670, 691, 704-709` | the same |
| parts and "waltz" found inside words, "1/16" as a metre | `ai.cpp:706-710` | open: MG-3948 covers the words, not the metre |
| brief accepts 10 styles only | `src/composer/brief.cpp:68-73`; the studio list has the same ten, `src/gui/brief_panel.cpp:60` | the same |
| text length ignored by brief to plan | `src/composer/brief.cpp`, `toPlanBrief` | MG-3949 (open) is for the AI plan; the offline plan needs it too |

Changed on main since this build, by reading only: a length in number words ("three minutes", MG-3385), and ranges for slow, fast and upbeat
(MG-1405). These would mend some of the misses and the slow tempos counted here. The phrasings can be run again on the next drop.

### Paper sentences

None is contradicted: they describe the pinned build or say "agreement, not correct reading". Two could mislead:
- `technical-report.md:674`, "reads written tempi (units, tempo words, ranges as the midpoint)". Proposed addition: "On a later build (a9fe87a1e0) a new
  exploratory set of 150 phrasings gave 356 of 465 stated values right, 35 wrong and 74 missed; 'one forty BPM' was read as 40."
- `technical-report.md:1880`, "A paraphrase or free-form follow-up would be exploratory and is not reported here." Proposed: add "One was run
  later (RP-409)."

### Not checked

Mood, creativity and complexity words; other seeds; other languages; briefs with filled fields, except length and style; the AI route; the studio window;
main itself. The classes were chosen by someone who knew the code, so the shares say what can go wrong, not how often it does.
