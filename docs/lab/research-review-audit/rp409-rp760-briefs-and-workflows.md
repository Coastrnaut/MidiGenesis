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
