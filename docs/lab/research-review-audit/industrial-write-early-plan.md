# The 20 industrial test songs of 22 December: plan (group R48)

Written 2026-12-22, 22:40 EST, before any reply, chart or stream of these 20 songs was opened. Results go to `industrial-write-early.md`.
Exploratory: no registered entry, no quality verdict, no ranking of models. Nothing is listened to. No model or paid call. No song is changed.

**Seen before this plan:** the sheet, the 20 requests, the `state` field of the 20 `record.json` files (at 22:40: 1 of 20 ended), the pages `song-faults-all.md` and
`songs-vs-request.md`, and the older industrial songs, on which the readers were tried (last section). Nothing else of the group.

## Songs

`f200/e11-funk` to `e30-funk` (the folder says funk only because of the counter). Names here: e11 to e30; they are **not** funk song numbers.
Opus 5.6 at max: e11 to e18, e21 to e28 (16). Fable 5.2 at max: e19, e20, e29, e30 (4). One attempt each, continuation allowed, program build 1996e5c352.
Sheet `industrial-write-early-1222`, version 1, file af52cce64416a560, the same in all 20 folders. By hash: system text b298ac240b8a2533, format bb63faa14a81757c, example
1eaab6ed5b1042ba, template bd3ef556aba37018. All 20 requests are the same outside THE IDEA. The ideas were written by hand, not drawn by the program.
All 20 are asked in 4/4, so nothing can be said about the sheet's 6/8 rule. The songs are never pooled with funk songs or older industrial songs.

**Dialect word:** the sheet says `"dialect": "industrial"`, and the program knows `funk` and `industrial`. The sheet's own example exports as `industrial` (368 notes, no fault) and is refused as `funk` (other lanes).
Command: `midigenesis.exe midi-export FILE.mgchart --dialect industrial --out X.mid`, and `chart lint`, from `check-1996e5c352/bin`.

**Text used:** `joined.txt`; else `reply.txt`; for a held run its pieces end to end. No song is counted until all 20 runs have ended. Songs in pieces: counts with and without them.

## Found while reading the sheet and the requests (no song seen)

1. **A drum row that is longer than one bar but not whole bars makes the program refuse the whole song, and the sheet does not say so.** It says "fills whole bars" for G, M, S and A lines only. A row may be
   shorter than a bar, but not 24 or 36 steps in 4/4. The older sheet has the same sentence: 20 of 100 older songs make no file, 14 of them for this reason. Repair without changing music: fill the row with dots.
2. Also refused, also not said: an S line in a guitar pattern.
3. `over` with a KIT pattern also clears MACH patterns, like `mute KIT`. The sheet says it for `mute` only.
4. On a guitar, `X` and `x` are always short: dashes after them do nothing, and `/ \ ~ '` on them do nothing. The program gives no remark. The sheet lists "- keeps ringing" and the marks without this limit.
5. "Every field below is binding", then "All the rest is a starting point". "Tuning" is called binding, but no request has a tuning field.
6. The asked form at the asked tempo is shorter than 2:45 in 17 of 20 requests (e23: 1:38). Not in e12, e19, e22. Step 1 of HOW TO WORK says what to do, so this is no conflict, but bar counts will differ from the request.
7. Five hooks open with a note, its upper neighbour and back (e11, e15, e26, e28, e30); the text then asks for another opening. The hooks of e24 (18 steps) and e29 (28) do not fill whole bars.
8. In C and C# (e15, e19, e22, e30) the low tonic lies below the guitar's and the bass's lowest string as the sheet gives them (D2, D1). In B (e16, e25) it lies outside the SUB range (C1 to A1).
9. "CHART 3 always the first line", but also "the plan first". Harmless: comment lines above CHART are fine. `SWING` above `CHART 3` is refused.
10. Every SOUND line gives a warning (it writes nothing). With `--strict-warnings` such a song would be refused.

## 1. What each request asks

**Fields of every request**

| field | met | near |
|---|---|---|
| title | SONG line, letter by letter | - |
| tempo (binding) | first tempo in the file within 0.5% | - |
| metre (binding) | first metre 4/4; other metres inside are listed | - |
| swing | SWING as asked (no line = 50) and the middle place of the offbeat sixteenths within 1.5 points | line only |
| front lanes (binding) | each starts a note in half of the bars or more | each plays |
| length | 2:45 to 3:45 to the last sound, tempo changes included | 5 seconds outside |
| scale | 85% of tuned notes in the scale, and no other place fits better | 70% |
| form (a suggestion) | order and bar counts as asked, "final" = "last" | up to two names not found, or fewer bars |

Not judged: groove family, pocket, whether the hook seed was used. Described only: highest note of the hook lane, how often, how early.

**Asked of every song:** 18 lanes or more; one place where nothing sounds for a beat; eight kicks or more a sixteenth apart; two bars in a row with the loud snare on beat three only; the last chorus
has the most lanes and the most loudness times notes per bar of all sections before the end part.

**Surprise and ending, one rule for each.** The section is found by its name, else by its place before the last chorus (then marked). `special48.py` holds the exact limits. A rule tests only the countable part, written here. **All 40 are also
read by hand** in text and file with the question "is the asked idea there: yes, partly, no, cannot tell?". Both answers are printed; where they differ, the hand reading is named as such and the rule is not changed.

| song | surprise: met if | ending: met if |
|---|---|---|
| e11 | in the bridge the snare repeats after 16 steps, 75% of the other lanes after 12 | only machine lanes for a bar or more, last hit low |
| e12 | hall: only METAL, IMPACT, MACH and PIANO; PIANO has 4 notes or more of the CHOIR tune | last strokes further and further apart, a stroke is last |
| e13 | break: 5 notes of the riff, four times as slow | last bar begins like an earlier riff bar and stops at step 9 to 12 |
| e14 | breakdown: CHOIR has the LEAD tune in rhythm and shape, with changed steps, no F# | SEQ last and alone; the others leave in 3 steps or more |
| e15 | collapse: hits grow and double; a roll of 8 at its end | held chord, then one metal hit 16 steps later or more |
| e16 | bass solo: BASS in each bar, else only kick, claps, guitars; guitars start where the bass does not | a bar with 3 low lanes in unison, then falling pitch |
| e17 | exactly one bar with B and no Bb, in the 4 bars before the last chorus | SEQ alone; its last bar is an earlier bar less one note |
| e18 | last chorus: a guitar has 4 notes or more of the piano tune | PIANO alone, then one low note, loudness 64 or less |
| e19 | error: 75% of the lanes play a bar from earlier, from two sections or more | lanes leave in 4 steps or more; two pitches left |
| e20 | four bars, one attack each, four different lanes | last start: low lanes before drums before snare; soft |
| e21 | drill: 4 passes, each a sixteenth shorter; roll at the end | STAB figure twice, nothing after it |
| e22 | stuck: 4 bars with PIANO, at most two other parts | last note is the lowest of the song and lasts a bar |
| e23 | minuet: only CLEAN, STRINGS, tambourine; 5 notes of the riff; then guitars | B to E in a low lane, then a hit on 5 lanes or more |
| e24 | static: 5 notes of the message backwards, and its forward rhythm on a drum | one metal or MACH lane alone, 4 hits or more in the message's rhythm |
| e25 | height: 6 bars without low lanes, nothing below C4; then 6 lanes at once | CHOIR goes down 4 notes or more and ends on C# |
| e26 | crash: the busiest tuned lane changes in 75% of the bars, 3 lanes or more | after the last big hit one lane, one pitch, 4 notes, softer |
| e27 | clock: one lane exactly even, the others later and later (15 ticks), back on the last beat | 3 passes of the riff, each a beat longer |
| e28 | feast: three lanes, same 5 notes, one beat apart | half a beat of silence after a full bar, then one lane |
| e29 | under water: controller 74 at 64 or less on half of the tuned lanes, opened later; 4 hook notes lower | lanes leave from high to low; one last start |
| e30 | chord on 4 lanes, a silent beat, then two PIANO notes | two chords, no chord right before them, room for a third |

Known weak spots: "misses a step", "by accident", "like an audience", "until it is only noise" cannot be counted; only the hand reading can speak about them.

## 2. Technical faults

The rules of `song-faults-all.md` hold for industrial songs too, with these changes (`faults48.py`): the 26 industrial lanes, guitar and ANVIL lines as the program builds them; ranges BASS D1 to G4, SUB C1 to A1 (the sheet's), guitars D2 to E6,
CHOIR C2 to C6, STRINGS E1 to E7, PIANO A0 to C8, synths none; one-voice lanes are SUB, LEAD and LEAD2; a clap is not a hand. "Sure" becomes "look" for four hands on the kit, a silent bar and an empty section, because this music is for a machine and the sheet
asks for a full stop. Hand drums and "last note rings" fall away. New: 13a marks on a chug, 13b dashes after a chug (point 4 above).
A song the program refuses is a fault of its own: line, reason, smallest repair.

## 3. New points of this text

| point | check |
|---|---|
| CHART 3 | line there, read as version 3, first line that is not a comment; remarks about `'` or `@` without effect must be 0 |
| SWING | line as asked; sounding swing as asked (delay written twice would show); patterns or sections with their own swing |
| BEND, SWELL, CC, DIP above the notes | lines that never act (rule 9a), against 77 of 80 older songs with such a line |
| `mute KIT` | lines that name KIT without MACH; machine percussion patterns that lose hits by it. The same for `over` |

## 4. Run facts

State, reason if it failed, joined or not, pieces, turns, minutes, output and thinking tokens, characters and share of comments, for each run. A run without a song counts as "no song" in "how many came back" and is left out below that.

## 5. What 20 songs can and cannot show

- Exact 95% intervals: 0 of 20 still allows 17%; 1 of 20 is 0.1 to 25%; 10 of 20 is 27 to 73%; 20 of 20 is at least 83%. So only common faults can be seen, and "none" does not mean "never".
- The songs are 20 different ideas, so each surprise is one single case. No rate by kind of surprise.
- Four Fable songs (0 of 4 allows 60%) are no comparison of models. They are listed by name only.
- No control group has these ideas with the old wording. Nothing here can be credited to the wording, CHART 3 or the model.
- Nothing says how a song sounds.

## Checks

- **Reader against the program:** the 80 older industrial songs that make a file hold 405,433 notes; my reader finds each one within 4 ticks and none is left over. It also names all 20 refused songs as faulty.
- **Made-up cases:** technical faults, refusals and new points 64 of 64; the 40 special rules, one planted and one near case each, 80 of 80; other fields 33 of 33. While building them, faults in 5 special rules, 2 crashes and 2 made-up cases were mended.
- **Every "sure" row is read by hand** in text and file before the counts are used, and 20 "look" rows drawn at random (seed 48). A wrong rule is changed once, for all songs, and the change is written down.
- **Everything runs twice** into new folders and is compared by hash.

**Older songs, separate column.** `f200/f200-industrial`: 100 songs, Opus 5.5 at high effort, sheet `industrial-harness-1212`, ideas drawn by the program. Same technical checks. Wording, build of the runs, model, effort and ideas all differ, so
a difference proves nothing about the wording. Their counts were seen while the readers were built.

Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-48/`. sha256 (first 16): `model48.py` 935564a4689844a1, `lib48.py` 373958ade0cde497, `match48.py` 1b89ec0674701daf, `faults48.py` a925eaef49ccdceb, `general48.py` c927e7334bd03b12, `special48.py` 37e1bbf386f02fb3, `run48.py` 027d9d2585faf4f8, `count48.py` 9b4d2e3aeb3abb5e, `export48.py` c82da7ba15965364, `brief48.py` bf3246aa15339b85, `old48.py` 4934608e9f384bc8, `toygen48.py` 42e724c4e8d20ee4, `toygen2.py` 676dc7a40e27e74f, `toyspec48.py` 5081e82f168cc9c9, `requests.json` 5c60fc0baf22dcc1, `old.json` 7f7e7adf79cb0f42.

## Added by the research lead, 22:46 EST (no song of the group was opened; no rule changed)

Points 1 to 3 of the list "Found while reading" were repeated on the sheet's own example: rows of 24 and 36 steps and an S line on a guitar are refused; rows of 12 and 16
steps are accepted; `over` with a KIT pattern in one bar removes that bar's MACH hits (32 hits become 16).

**The 14 older songs with an unfinished drum row** (3, 34, 36, 38, 42, 43, 46, 53, 65, 66, 71, 80, 83, 86): the row that stops the program was read in each. In 13 the writer stopped after the last hit, so only rests
are missing; in song 46 one row has 33 steps, which looks like a miscount. With dots up to the bar line all 14 export (`research-r/chk-r48/fix.py`, 40 rows in all; only the first row of each song was read). So the repair "without changing music" holds for
13 and is a guess for one.
**For the 20 new songs:** a song refused for this reason counts as refused in the main table. The repaired copy is shown beside it, never instead of it.

## Amendment of 2026-12-22, 23:22 EST (before counting with it)

**Seen when this was written:** the 15 songs that came back were exported and counted with the rules above, and the surprises and endings of all 15 were read. In one song (e27)
five "sure" rows of rule 9a (bends with no note under them) turned out to have one common cause that no rule names. Nothing was counted for it in any other song, new or old.

**New rule 16, for new and older songs alike.** A `G` line that begins with dashes does not carry on the note of the line before. The note ends at the bar line, and the program gives no remark.
Tried on a made-up song: `O---` at the end of one line and `----` at the start of the next lasts 4 steps; the same signs inside one long line last 12. (`sheet-marks-audit.md`, row 81, already says so of the program. The sheet only says "- keeps ringing".)

- **16a, sure:** a `G` line begins with a dash, and the line before it in the same pattern ends with a note still ringing (`O` on a guitar, any hit on another lane), and that note sounds in the song. Lines of
  comment, BEND, SWELL, CC and DIP in between do not count; any other line breaks the link.
- **16b, look:** a `G` line begins with a dash, but no such note stands before it.

Repair without changing the notes: write both bars in one `G` line. No other rule changes; the 9a rows of e27 stay as they are and are named as one cause.

**The remarks, no rule changed:** the program writes remarks in two forms. `count48.py` counts only those with a code ("warning chart.control.outside: ..."). The other form ("line N: warning: SOUND writes nothing", "note: PIANO already plays here")
has no code and is read from the saved logs.
