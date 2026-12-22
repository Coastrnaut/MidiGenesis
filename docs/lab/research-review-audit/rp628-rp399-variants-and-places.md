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
