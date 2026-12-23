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

## Results (2026-12-22, 20:25 EST)

Both runs were complete and equal in every note, refusal and judgement: 28 songs for kinds, changes and quotes, 7 albums for seams. About 12,000
commands. One script fault was corrected after the first seam run stopped: album song names may hold no underscore, so `01_ignition` went in as
`01-ignition`. No rule changed. The script is now `e_seams.py` 16c499707ba95400; albums 1 to 6 had finished before the correction.

### RP-628: kinds of variant

56 places, 1313 versions. No version changed anything outside its bars; all 1313 planted changes outside were found; all six known versions were
judged right at every place. Medians over songs (n songs in brackets):

| Kind | L: written lead | | | E: engine-written part | | |
|---|---|---|---|---|---|---|
| | Changed | Rhythm kept | Contour kept | Changed | Rhythm kept | Contour kept |
| A. New notes | 0.81 (28) | 0.38 | 0.50 | 0.25 (27) | 1.00 | 0.86 |
| B. Joined | 0.81 (28) | 0.38 | 0.50 | 0.25 (27) | 1.00 | 0.86 |
| C. Joined, section named | 0.81 (28) | 0.38 | 0.50 | 0.25 (27) | 1.00 | 0.86 |
| D. Other engine | 0.88 (28) | 0.44 | 0.35 | 0.77 (27) | 0.50 | 0.34 (26) |
| F. Ornamented | 0.27 (28) | 0.72 | 0.83 | 0.24 (28) | 0.76 | 0.89 |
| G. Plan engine, new seed | 1 song only | | | 0.00 (28) | 1.00 | 1.00 |

Contour by chance is 0.33 to 0.42. So another engine (0.34, 0.35) keeps no more contour than chance.

**Differences between kinds** (median difference, first minus second; exact sign test, Holm over 15):

| Pair | L | E |
|---|---|---|
| A-F | shown: changed +0.56 more, rhythm 0.33 less, contour 0.36 less (all p <= 4e-05) | not shown |
| A-D | not shown | shown: D changes 0.48 more (p 1.2e-05), keeps 0.39 less rhythm (p 0.0003); contour not shown (p 0.066) |
| A-G | one song, not estimable | shown: G changes 0.25 less (p 7.9e-05); rhythm and contour not shown |
| A-B, B-C | median difference 0 | median difference 0 |

**How often equal, at the same seed.** B and C: all 227 versions, in 55 of 55 places [0.94, 1.00]. A and B: 100 of 140 versions at L, 66 of 87 at E;
all versions equal in 20 of 28 places [0.51, 0.87] and in 22 of 27 [0.62, 0.94]. By the protocol's rule A, B and C are the same in practice.
A equals D, F or G in no case.

**Equal within a kind, or equal to the old bars.** A, B, C, D: none, by design; the command drops them. The price is fewer versions: the engine of the
part had only one new version for five wanted in 12 of 28 E places, and none in one. F: 16 of 560 pairs equal, 21 of 280 versions are the old
bars unchanged. G: 65 of 140 versions are the old bars, all five in 13 of 28 songs; `mgl patch` reports success all the same.

**Refused.** A, B, C: 1 of 56 places (nothing new to offer). D: engines refused 15 of 140 times at L and 58 of 140 at E, often because the register is narrower
than 24 semitones or the span is under five or eight bars. F: none. G: 135 of 140 at L (`mgl.tx.no_engine`): 27 of 28 leads are written themes.
Into the song: `proposals accept` was refused for all 372 versions tried (`ws.merge.conflicts`, `plan_not_merged`; known, MG-4112);
the merge with the plan kept took all 372, with the right notes.

**H, named changes** (preview, counts only): 2240 asked, 298 not possible at the place, with a reason; none touched notes outside. 39 of the 40 changes worked in at
least 5 songs at E or L. `rhythm.quantize_sixteenth` had nothing to do in all 56 places. Contour and equality are not estimable: the notes are not returned.

**Mixed:** not_run, no such kind.

**Answer.** "Kind" is a real difference only between new notes, another engine, and changes of the old notes. Which one keeps more depends on the part: for a
written lead, ornamenting keeps most; for an engine-written part, a new seed often changes little or nothing. "Joined" and "section named" are
not kinds of their own here.

### RP-399: quotes

20 of 28 songs have the place (8 donors have no passage of 8 notes over 8 beats); 17 have one for the self-quote. Found = exact or named, 95% intervals.

| Case | `top` | `all_voice` | `combined` |
|---|---|---|---|
| Quote | 20/20 [0.83, 1.00] | 20/20 [0.83, 1.00] | 18/20 [0.68, 0.99], **fail** |
| Changed quote | 0/20 (not required) | 0/20 (not required) | 11/20 [0.32, 0.77], **fail** |
| Self-quote | 0/17 (not required) | 0/17 (not required) | 13/17 [0.50, 0.93], **fail** |
| Nothing planted, same rhythm, four-note close | 0/20 each [0, 0.17] | 0/20 each | 0/20 each |

`top` and `all_voice` pass. `combined`, the only mode for changed quotes and reuse, does not. Planted wrong answers: another source was accepted 0 times; another place once, in
`main-01` self-quote. There the song really has the same phrase at the second place too, so the planted answer was not wrong.

The word `hit` says little about these songs: with nothing planted it comes 8 of 20 times in `top`, 11 in `all_voice`, 15 in `combined`. The songs share engines and
patterns, so these are shared figures, not false alarms by the tool's own rule. Read the places, not the word.

*Not planned, done after the misses were seen* (`g_misses.py` d34b3c0eb81955d1, `h_alone.py` 8e90eab921ccf81a; twice, equal):
- 5 of the 9 missed changed quotes were my fault: the last note was one of the altered ones, so what stays equal is shorter than the tool's own minimum of 8
  beats. Of the 15 that meet the minimum, 11 were found.
- 10 misses meet the minimum. I left only the two parts concerned in the songs and ran the same command. **7 of 10 were then named to the tick.** In the full songs a longer
  shared passage of *another* part at the same time took the place (often the bass), and in 3 of the 7 the list was also cut at its limit of 64.
- 3 stay missed alone (`main-21` quote, `main-05` and `02_long_watch` self-quote): the place is swallowed by a longer passage of the same part. In
  `main-21` it is listed, but four times too long, because note spacing is not compared.

### RP-399: seams

**Pass.** All 7 clean albums report no failure. 21 of 21 seams right in each of the four cases (84 of 84; 21/21 is [0.84, 1.00]): the right field, the right two songs,
no other seam. Planted wrong answers accepted: 0 of 252. My tempo ratios agree at every seam. The relation was "free" at 4 of 21 seams, since no word fits.
Limit: the key itself is the program's reading, and moved songs were read as moved in all 21 cases.

### For engineering

1. **A quote in one part is hidden by a longer one in another part.** `overlap()` in `src/analysis/originality_spans.cpp:178` compares only times, not parts; `onePerPlace` (line 182 on) then
   drops the shorter passage, and it is not counted in `dropped`. Command: `midigenesis_ws.exe studio screen --references run1/02_long_watch/refs-0.json
   --project run1/02_long_watch/Q --branch q0 --mode combined --json`: LEAD_A bars from tick 97920 are missing; with two parts (`M.refs.json`, `M`) they are listed exactly.
   Confirmed twice. Acceptance: both are listed, or the hidden ones are counted.
2. **`--context-section` changes no note.** Same command with and without it, `studio part alternatives --track 4 --start-bar 4 --end-bar 8 --n 5 --seed 20261203 --context
   [--context-section 1]`, song `main-01`: 227 of 227 versions equal over 55 places. By reading only: `applyContext` (`src/generators/region_context.cpp:112`) never uses the notes or chord of
   the chosen section; only the motif step does (`edit.cpp`, `spec.motif`), and this command has no option for it. The report names the section as read.
   Acceptance: offer the motif step, or say in the help and the report that the section changes nothing without it.
3. **`mgl patch` with `regenerate_phrase` reports success when no note changed** (65 of 140). The dead seed is known; the missing message is the point.

### Not checked

Sound and preference; mixed variants; the notes of the catalogue's changes; variant jobs of the window; locked first and last songs (MG-3881); ordering by likeness; a search for a melody over
a bass (no command); changed quotes with added or left-out notes (see `rp582-rp768-rp539-runs.md`); real music. RP-399 therefore stays partly measured.

### Sentences in the papers

No sentence is contradicted. Two additions are proposed:
- `docs/lab/paper/technical-report.md:1789` (RQ19). Old: "Measured on made-up pairs only (2026-12-22, a later ungated build)". Proposed: "Measured on made-up pairs and on passages planted in
  the project's own songs (2026-12-22, later builds)", and at the end of the cell: "In 20 songs with one planted passage, the exact modes named the place in 20 of 20 and the combined mode in 18 of 20
  (`research-review-audit/rp628-rp399-variants-and-places.md`)."
- `docs/lab/paper/manuscript.md:467`. Old: "implemented, tested-repo; no CLI entry point". Proposed: "implemented, tested-repo; no CLI entry point at the pin (later builds have `studio screen`)".

### Small planted case for finding 1 (written 21:01 EST, before it ran)

Script `j_planted.py` 31e48c569df2c219. Two songs of random notes with a LEAD and a BASS. A LEAD passage of 12 notes is in both. Five draws per row, on both program copies.
If the tool compares only times, then:

| BASS passage shared by both songs | LEAD named | BASS named |
|---|---|---|
| none | yes | no |
| 40 notes, no LEAD passage (control) | no | yes |
| 40 notes, over the LEAD passage in both songs | **no** | yes |
| 40 notes, over it in the song only, or in the source only | yes | yes |
| 9 notes, over it in both songs | yes | **no** |

One row that comes out otherwise in one draw means the cause is not shown.
