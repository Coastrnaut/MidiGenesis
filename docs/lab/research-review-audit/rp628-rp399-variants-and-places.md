# Do kinds of variant differ, and are quotes and seams named at the right place? (RP-628, RP-399)

Protocol written 2026-12-22, 18:25 EST, before any command ran on one of the songs below. Only six made-up songs were used until
then. Everything here is exploratory. Nothing was listened to, and different does not mean better. Results are added below the
protocol; the protocol is not changed after a result.

## Protocol

### Inputs

- 28 songs, seed 1: the 24 committed plans `tests/fixtures/r6/main/songs/main-01.mgl` to `main-24.mgl` and the four songs of
  `tests/fixtures/album`, with LF line ends. The list of 28 file hashes has sha256 `93a0ea65...155c235d`.
- Programs: copies of the read-only drop `build-proto-37b6567bed`, all 30 program files checked against its sums.
  `midigenesis.exe` 728a4267b6fa8a00, `midigenesis_ws.exe` 84758f11feda6888, `midigenesis_mcp.exe` 2b6d972496f8f89f.
- Scripts in `C:/GIT/MidiGenesis-tmp/research-r/runs-20/` (sha256, first 16 digits): `common.py` 9d8370845264ceb1, `lib20.py`
  8f95e260de3f62e1 (both from group R8), `a_kinds.py` 6f933211b734664c, `measure.py` ff45a7199d6b7014, `b_kinds.py`
  b0a20c1cbaaffbbc, `c_changes.py` e9f47e543ed3eb09, `d_quotes.py` 2ecf03430e4bceb5, `e_seams.py` e1ee90c68f551e4a.
- Every command line is kept in `commands.jsonl` there. No model, no network, no audio.

### RP-628: the kinds, named by what the program does

The names come from the source, not from the item. The item's words are rule-only, mutation-only and mixed.

| Kind | Command | What it does (source at 37b6567bed) |
|---|---|---|
| A. New notes | `studio part alternatives` | An engine writes the bars again; the old notes are removed and not read (`edit.cpp`, `regenerateRegion`) |
| B. New notes, joined | the same, `--context` | The notes of A; then the first notes wait for a note that rings in, and the last note moves to a chord tone if it starts in the last beat (`region_context.cpp`, `applyContext`) |
| C. New notes, joined, section named | the same, `--context-section N` | As B. By reading, the step uses the named section only to decide whether there is any context, so C should equal B |
| D. Other engine | the same, `--engine ID` | As A with an engine that the person names |
| F. Ornamented | `midigenesis restyle` | The old notes stay; some get a grace note, a passing or neighbour note, a later start or another octave. Default amounts |
| G. Plan engine, new seed | `mgl patch`, `regenerate_phrase` | The whole plan is made again with a new seed and the bars are taken from it |
| H. One named change | stdio tool `evolve.mutate` | One change of the mutation catalogue. It is a preview: note numbers and counts come back, not the notes |

A, B, C, D and G are rule-only. F and H are changes of the old notes (mutation-only). **Mixed is not_run:** no command offers a
version that mixes both. Searches that pick by metrics, and generation with a model, are left out.

**Places, up to two per song.** L: the first part with the lead role. E: one other pitched part that an engine wrote, drawn. In both,
the four bars from the bar of the first note.

**Versions.** Seeds 20261203 to 20261207 for A, B, C, F and G. For D five engines, drawn from those listed for the role
(`strategies --role`), at seed 20261203. For C the nearest section before the bars, else the nearest after them. For H the 40 changes
of the motif, rhythm and arrangement families that touch notes, once each per place.

**Measures of one version against the old bars.** A song's value is the median of its versions.
- *Changed:* share of old notes with no note at the same start and pitch.
- *Rhythm kept:* starts in both, divided by starts in either. The older page used the share of old starts kept, which a dense line
  meets by chance; it is given too.
- *Contour kept:* the highest note at each start that both have; the share of steps that go the same way (up, down, level). At least
  three shared starts, else not estimable. *Chance* is the same share with the new pitches shuffled 200 times.
- *Equal:* same starts, lengths, pitches and loudness. Counted within a kind, and between two kinds at the same seed.
- *Refused:* the command is refused; and whether the first version of A, B, C and each D can be taken into the song with
  `proposals accept`, and if not, with a merge that keeps the plan.

**Do two kinds differ?** Compared: A-B, B-C, A-D, A-F, A-G, on three measures, for L and E apart. A difference is called *shown* only
if the median difference between the songs is at least 0.10 and the exact two-sided sign test, corrected for the 15 tests of that
place (Holm), is below 0.05. Otherwise "not shown". Two kinds are called *the same in practice* if versions with the same seed
are equal in at least half of the places.

**Planted failures.** At each place six known versions of the old bars are measured: itself, one pitch changed, one loudness changed, a
whole tone up, upside down, all late. In each version one note outside the bars is changed and must be found.

### RP-399, quotes: `studio screen`

For each song (the host) the next song is the donor. A passage is a run of whole bars, two or as many as eight beats need, with at
least 8 notes, 3 pitches and 8 beats; the screen's own minimum is close to this. It is drawn from the donor's highest lines and
put into the host's lead part (else its first pitched part). The screen gets the donor and three other songs as sources.

| Case | Planted | Must be named |
|---|---|---|
| Quote | the passage, moved by 1 to 6 semitones | in all three modes |
| Changed quote | the same, every fifth note altered | in the mode `combined` |
| Self-quote | a passage of the host, later and moved | in `combined`, under reuse within the song |
| Nothing planted | none; same place, same donor | no |
| Same rhythm | the donor's rhythm, every step to another interval | no |
| Four-note close | one closing figure put into both songs | no |

*Exact:* the place is right to the tick. *Named:* the reported place holds 90% of mine and is at most twice as long. In both the source
place must hold the passage, or an equal passage of that source. *Pass, per case and mode:* every song that has the place is as the table says.
A share is given with an exact 95% interval. **Planted wrong answers:** another place and another source are offered for each report; both must be rejected.
Also counted: how often the outcome is `hit` with nothing planted, and how often another source is named at the place.

### RP-399, seams: `studio album relations`

Seven albums of four songs in file order, 21 seams. Every song is added from its exported file. The clean relation plan is written from the
keys that the program reads from the notes, by my own reading of the words (same, relative, dominant, subdominant, step), and from my own
tempo ratios (within 1%). Each seam also gets a band for tempo ratio and for key distance. The clean album must report no failure.

| Case, at every seam | What must be named |
|---|---|
| A wrong key word in the plan | that seam only |
| The second song moved to another key | that seam, and the next one if its relation breaks too |
| The second song a quarter faster | that seam and the next one |
| Only the last bar of the first song a quarter faster | that seam only |

My list of failing fields and song names is computed from the change alone and must equal the report's list. *Pass:* all cases right.
**Planted wrong answers:** the list of another seam, and an empty list, are offered; none may fit. The keys themselves are the program's; how often
they are wrong is group R10's question. A key that cannot be read makes the key cases of its seams impossible.
Not run: locked first and last songs. The command `album sequence` has no such option (MG-3881 is pending).

### Runs and what the answer can be

Everything runs twice in separate folders. Notes, refusals and judgements must be equal; a difference voids the case until it is explained. Counts have
n and, for shares, an exact 95% interval (Clopper-Pearson). The songs are not a random sample and share engines, so an interval describes this set only.
"Not estimable" and "nothing found" are possible answers.

### Changes from the older protocols (P-M3 in rp-loop-m.md, P2 in rp-loop-d.md)

- P-M3 asked for bars 1 to 4 and 20 songs. 13 of those leads are silent there, so the bars start where the part first plays; all 28 songs are used, and an
  engine-written part is added because 19 of 20 leads are written themes.
- P-M3's pass rule (no two identical versions) is met by design, since the command drops equal versions. It is replaced by the comparison of kinds.
- P2 had one quote and one wrong key. Here every song and every seam is used, with controls. No test suite is run.
- "Keep-what" controls against temperature, attempts until a version is accepted, and what a listener hears cannot be tested here.

## Results (2026-12-22, 21:07 EST)

Both runs were complete and equal in every note, refusal and judgement: 28 songs, 7 albums, about 12,000 commands. One script fault was corrected after the first seam run stopped: song names in an album may hold no underscore, so `01_ignition` went in as `01-ignition`. Albums 1 to 6 were finished by then; no rule changed. The script is now `e_seams.py` 16c499707ba95400.

### RP-628: kinds of variant

56 places, 1313 versions. None changed anything outside its bars; all 1313 planted changes outside were found; all six known versions were judged right at every place. Medians over songs, n in brackets:

| Kind | L: changed | Rhythm kept | Contour kept | E: changed | Rhythm kept | Contour kept |
|---|---|---|---|---|---|---|
| A, B, C (the same medians) | 0.81 (28) | 0.38 | 0.50 | 0.25 (27) | 1.00 | 0.86 |
| D. Other engine | 0.88 (28) | 0.44 | 0.35 | 0.77 (27) | 0.50 | 0.34 (26) |
| F. Ornamented | 0.27 (28) | 0.72 | 0.83 | 0.24 (28) | 0.76 | 0.89 |
| G. Plan engine, new seed | 1 song only | | | 0.00 (28) | 1.00 | 1.00 |

Contour by chance is 0.33 to 0.42, so another engine keeps no more contour than chance.

**Shown differences** (median difference between songs, exact sign test, Holm over 15):
- L: A changes 0.56 more than F, and keeps 0.33 less rhythm and 0.36 less contour (all p <= 4e-05).
- E: D changes 0.48 more than A (p 1.2e-05) and keeps 0.39 less rhythm (p 0.0003). G changes 0.25 less than A (p 7.9e-05).
- All others: not shown. A-B and B-C have a median difference of 0. A-G at L: one song, not estimable.

**Equal at the same seed.** B and C: all 227 versions, in 55 of 55 places [0.94, 1.00]. A and B: in every version at 20 of 28 L places [0.51, 0.87] and 22 of 27 E places [0.62, 0.94]. By the protocol's rule A, B and C are the same in practice. A never equals D, F or G.

**Equal within a kind.** A to D: never, because the command drops equal versions. So it may offer fewer: one instead of five at 12 of 28 E places, none at one. F: 16 of 560 pairs; 21 of 280 versions are the old bars. G: 65 of 140 versions are the old bars, all five in 13 of 28 songs.

**Refused.** A, B, C: 1 of 56 places each (nothing new to offer). D: 15 of 140 at L, 58 of 140 at E, often because the register is too narrow or the span too short. F: none. G: 135 of 140 at L (`mgl.tx.no_engine`; 27 leads are written themes). `proposals accept` refused all 372 versions tried (`plan_not_merged`, known, MG-4112); a merge that keeps the plan took all 372 with the right notes.

**H, named changes** (counts only): 2240 asked, 298 not possible there, with a reason; none touched notes outside. `rhythm.quantize_sixteenth` had nothing to do at all 56 places. Contour and equality are not estimable, because the notes are not returned. **Mixed:** not_run, no such kind.

**Answer.** New notes, another engine and changes of the old notes differ. "Joined" and "section named" are not kinds of their own here. For a written lead, ornamenting keeps most. For an engine-written part, a new plan seed often changes nothing.

### RP-399: quotes

20 of 28 songs have the place (8 donors have no fitting passage); 17 have one for the self-quote. Exact or named:

| Case | `top` | `all_voice` | `combined` |
|---|---|---|---|
| Quote | 20/20 [0.83, 1.00] | 20/20 [0.83, 1.00] | 18/20 [0.68, 0.99], **fail** |
| Changed quote | 0/20, not required | 0/20, not required | 11/20 [0.32, 0.77], **fail** |
| Self-quote | 0/17, not required | 0/17, not required | 13/17 [0.50, 0.93], **fail** |
| The three controls | 0/20 each [0, 0.17] | 0/20 each | 0/20 each |

Planted wrong source: accepted 0 times. Planted wrong place: once, in the `main-01` self-quote, where the song really has the phrase at that place too. With nothing planted the outcome is still `hit` in 8 (`top`), 11 (`all_voice`) and 15 (`combined`) of 20 songs. The songs share engines. Read the places, not the word.

**Why `combined` misses** (not planned; `h_alone.py` 8e90eab921ccf81a, twice and equal; `i_hidden.py` d2e51356a1bf5690):
- 5 changed quotes were my fault: the last note was an altered one, so less than the tool's minimum of 8 beats stayed equal. Of the 15 others, 11 were found.
- 10 misses meet the minimum. With only the two parts concerned left in the songs, 7 of them were named to the tick. In the full report of these 7:
  - 3 are covered by a longer passage of **another part** (`main-03` changed quote; `main-24` and `03_squall_line` self-quote);
  - 2 (`02_long_watch`) are listed for LEAD_A and LEAD_O read as one line, far too long, instead of for LEAD_A;
  - 2 (`main-08`, `01_ignition`) fall in reports cut at 64 entries (70 and 30 left out); that is the likely cause, not a tested one.
- 3 stay missed: a longer passage of the same part swallows them. In `main-21` it is four times too long, because note spacing is not compared.

**Small planted case** (`j_planted.py` 31e48c569df2c219; predictions committed before it ran, fa08ee87c5). Two songs of random notes with a LEAD and a BASS; a LEAD passage of 12 notes is in both; five draws per row. All 30 came out as predicted, and equal on the later program copy 1996e5c352:

| BASS passage shared by both songs | LEAD named | BASS named |
|---|---|---|
| none | 5/5 | 0/5 |
| 40 notes, no LEAD passage (control) | 0/5 | 5/5 |
| 40 notes, over the LEAD passage in both songs | **0/5** | 5/5 |
| 40 notes, over it only in the song; only in the source | 5/5; 5/5 | 5/5; 5/5 |
| 9 notes, over it in both songs | 5/5 | **0/5** |

So the longer passage hides the shorter one of another part when they overlap in time in both songs. `dropped` was 0 each time.

### RP-399: seams

**Pass.** The 7 clean albums report no failure. In each of the four cases 21 of 21 seams are right [0.84, 1.00], 84 of 84 in all: the right field, the right two songs, no other seam. Planted wrong answers accepted: 0 of 252. At 4 seams no relation word fits ("free").

### For engineering (all three come again on program copy 1996e5c352; `k_new.py` 5022724edf31567e)

1. **`studio screen --mode combined` hides a quote behind a longer one of another part**, and does not count it in `dropped`. Cause: `overlap()`, `src/analysis/originality_spans.cpp:178`, compares only times. In folder `runs-20`: `midigenesis_ws.exe studio screen --references run1/main-03/refs-2.json --project run1/main-03/Q --branch q2 --mode combined --json`: no entry for LEAD at tick 46080; with `run1/main-03/M.refs.json` and `run1/main-03/M` (two parts) it is there. Acceptance: the third row of the table above names both.
2. **`--context-section` changes no note.** `studio part alternatives --track 4 --start-bar 4 --end-bar 8 --n 5 --seed 20261203 --context --context-section 1` on `main-01` gives the five versions of the same command without the section, and reports the section as read. By reading only: `applyContext` (`src/generators/region_context.cpp:112`) does not use the section's notes; only the motif step does, and this command has no option for it. Acceptance: offer that step, or say that the section has no effect.
3. **`mgl patch` with `regenerate_phrase` reports notes added and removed when every note is the same**: `main-01`, BASS, bars 1 to 4, seed 20261203: `notesAdded` 32, `notesRemoved` 32, and start, length, pitch and loudness of every note are as before. Acceptance: it says that nothing changed.

### Not checked, and the papers

Sound and preference; locked first and last songs (MG-3881); ordering by likeness; a search for a melody over a bass (no command); changed quotes with added or left-out notes (see `rp582-rp768-rp539-runs.md`); real music. RP-399 stays partly measured. No sentence of the papers is contradicted. Two additions are proposed:
- `docs/lab/paper/technical-report.md:1789`, after "(`research-review-audit/rp582-rp768-rp539-runs.md`)": "In 20 of the project's own songs with one planted passage, the exact modes named the place in 20 of 20 and the combined mode in 18 of 20 (`research-review-audit/rp628-rp399-variants-and-places.md`)". The old words "on made-up pairs only" become "on made-up pairs and planted passages".
- `docs/lab/paper/manuscript.md:467`. Old: "implemented, tested-repo; no CLI entry point". Proposed: "implemented, tested-repo; no CLI entry point at the pin (later builds have `studio screen`)".
