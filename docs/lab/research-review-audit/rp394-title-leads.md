# RP-394: ideas known only by a paper title
Research, 2026-12-23 EST. No ledger change. Work files (texts, test songs, outputs): `C:/GIT/MidiGenesis-tmp/research-r/R139/`.

## Answer

Of 18 ideas, **2 are backed and useful**, **11 are covered already** and **5 are closed**. Nothing here rests on a title or an abstract.

1. **How close is each return of a theme?** MidiGenesis lists a return only when it is exact (it may be moved as a whole, or run at half or
   double speed). Change one note and it leaves the list. A composer who wants a looser or closer reprise has no number to choose by.
2. **Same tune, other instruments.** The preview counts moved and removed notes per part. It does not say whether melody shape, rhythm,
   register and doublings survived.

The product was compared with main at 420db9ac30 (code and guides) and tried on one 24-bar test song with the read-only build 336579c95f.
"Tried" below means a command was run; "read" means only its code or guide was read. Nobody listened to anything.

## The two useful ideas

**A. Closeness of a reprise** (chosen theme resemblance; looser or closer reprise)

- Source: Luo, Guo, Shi and Reiss, *How Close to the Theme?*, arXiv 2611.01047v2, read in full. Asking a model for high, middle or low
  closeness gave the right direction but not the degree: 3.2 to 21.1 % of the real gap. Listeners did not notice the label (+2.9 of 100,
  p = 0.24). What followed their ratings best was the share of three-interval groups of the top line that both passages have (+6.7 points
  per standard deviation). Picking the closest of twelve unlabelled results did as well as the label on melody, rhythm and duration.
- Today: `studio melody recurrence` (tried). With one note of the third return raised by two semitones, that return left the list (3 places
  became 2). Only an average over sections of the same type moved (0.7 to 0.5). `studio part alternatives` (tried) writes several versions of
  the chosen bars, but gives only notes added and removed. A literal reprise is already easy: repeat the THEME in the plan, or copy the bars.
- For the musician: a closeness figure beside each return and each proposed version, and sorting by it. No slider that promises a degree.
- One test: a planted song with an exact, a transposed (in semitones), a one-note-changed and an unrelated passage. The figure is 1 for the first two, between
  for the third, lowest for the fourth, and the third is listed as a near return. It is a guard, not a quality score.

**B. New instrumentation, same tune** (keep contour, rhythm, register and voicing separately)

- Source: Le and Yang, *METEOR*, arXiv 2409.11753 (IJCAI 2025); method through a page reader, evaluation and limits read directly. Melody
  fidelity is measured apart from texture: 0.632 against 0.271 and 0.527 for two earlier systems. Forcing the melody made the other controls
  less exact. Out-of-range notes were 0 to 4.8 %. Doubling is not discussed, so the counterexample in the idea stays ours.
- Today (read): the assistant tool `arrangement.orchestrate` previews octave moves and thinning, with counts per part. The orchestration
  review names doublings and can allow them. `melody.vary` already says whether the contour was kept; the orchestration preview does not.
- For the musician: "melody shape kept, rhythm kept, register moved up an octave, doubling with strings lost", before accepting.
- One test: a lead doubled at the octave by strings, moved to another instrument. The preview reports the four facts separately, and a planted
  lost doubling and a planted changed contour are each named.

## All ideas

| # | Idea | Source read | Verdict |
|---|---|---|---|
| 1 | Accompaniment against a constraint at a bar | Grachten and Nistal, arXiv 2503.06346, full. Audio, sets of 5-second windows; it cannot point at a bar | Covered: `adherence --findings`, `studio theory harmony-notes` name part, bar and beat (read) |
| 2 | Backing response to a held lead | Same paper; it leaves a value per song to later work | Closed: no measure read that works for one song. A lock already holds the lead |
| 3 | Score differences by level | Antila and others, TENOR 2017, full. One worked example, no users | Covered: Review page, History and Compare; `studio plan diff` (read). `studio branch diff` gives totals only (tried) |
| 4 | Notation conversion checks | Nápoles López and others, DLfM 2018 (all but the end) and MEC 2019 (full): every conversion lost something; worst case near 30 % of notes with another end | Covered: `export --roundtrip-report` (tried: 722 of 722 notes matched, the lost intent named), `score-check` (read) |
| 5 | New voices around a protected bar | Pati and others, arXiv 1907.01164, nearly all. It fills a gap between two contexts, the reverse case | Covered: region lock and `studio part alternatives` (tried: bar 10 kept, bars 9, 11 and 12 rewritten) |
| 6 | Predicted beat against tapping | arXiv 2611.14971 and GlobalTap, 2611.11137, both through a page reader. The first used no human taps | Closed: MidiGenesis plays its own known beat and has no tap input. If tap tempo is ever added, accept half and double speed and a constant offset: people choose different levels |
| 7 | Voice leading across a chord change | arXiv 2609.19397, page reader. The cheapest next step can end in a dead end | Covered: `studio theory check` (tried), and the voice-leading engines search the whole progression (read) |
| 8 | Fill of any length between two phrases | Chang and others, arXiv 2108.05064, to the user study; Tan and others, 2210.02829, most. Naming the section to resemble helped: 3.42 against 2.97 and 2.64 of 5 | Covered: `studio part alternatives --context --context-section N` (first option tried) |
| 9 | Theme resemblance; looser or closer reprise | see A | **Backed and useful** |
| 10 | Phrase carried across tracks | He and others, *TOMI*, arXiv 2506.23094, full. One clip, many places, each with its own change. No test of recognition | Covered: one THEME named by several tracks and sections; paste into the active track; pipeline changes (read). `studio motif answer` stays in the same part |
| 11 | Reorchestration | see B | **Backed and useful** |
| 12 | Scores by musical tradition | Mehta and others, arXiv 2412.04100, most: 14.6 % of data from the Global South. Bai and others, 2611.28765, in part: about versions of one work | Closed: neither shows a score raised by dominant styles. An unknown style is refused, not scored (tried: `analyze --weights raga`) |
| 13 | Tension peaks on picture cues | Ebrahimzadeh and others, arXiv 2511.19342, full: nothing on picture. *NarraScore*, 2602.09070, most: audio, and by its own limits not exact to the frame. *Narrative Suspense as Musical Tension* (doi 10.1145/3767308.3835878): no open text found, not read | Closed for picture timing. Tension shape is covered by `tension-rank` (read) |
| 14 | Imported MIDI as editable plan | *Decomposer*, arXiv 2607.01849, main text. Exact conversion is unreadable; readable programs lose notes (onset F1 0.60 on real files) | Covered: `mgl decompile` keeps every note, `import --estimate` marks guessed chords as guesses (both tried). The plan has the unreadability that the paper describes |
| 15 | Ranked ABC candidates, bad-patch recovery | Liu and Tang, 2609.23665, to 5.2; Fernandes and others, 2609.34994, most; *SeraEdit* (author's copy). A model asked to leave bars alone kept 8,886 of 9,043. *Auditable Constraint-First Reranking* (doi 10.1109/access.2026.3751322): not read | Covered: locks refuse the change, `chart repair` has at most two attempts, `tension-rank` ranks (read). The figures are theirs and say nothing about MidiGenesis |
| 16 | Drum fill at a section boundary | Dahale and others, arXiv 2209.00291, most. Three musicians liked fills over none; context was not tested apart | Covered: **Drum fill in** in the Section inspector, `generate --drums-follow-parts` (read) |
| 17 | Groove edits that spare harmony, new texture on a kept skeleton, drums that follow other parts, hook returns, audible transitions, drum and bass timing, lyric stress | No paper named in the idea | Covered: `beat-feel`, `restyle`, `--drums-follow-parts`, `studio melody recurrence`, `seam-preview`, `bass-lag`, the lyric fit window (read) |
| 18 | Vocal layers, old patches in live coding, style examples beside advice, story arc, phrasing by metre | No paper named in the idea | Closed: nothing to read, so nothing to attribute. A new idea needs its own source |

The item also asks that the ideas in `docs/lab/literature-llm-composition.md` carry a grade and a status. The grades [V], [P] and [U] are there.
Whether each is built is not stated; the page is a note of 2026-12-02, and engineering's ledger holds that state.

## Limits

- No PDF was added to `docs/lab/pdf`; open papers outside the folder were read as web text. "Page reader" means a tool answered questions
  about the page, so those rows are weaker than a full read.
- One test song, one seed. "Covered" means that a function exists, not that it works well for music. `arrangement.orchestrate` was not run.

## Closing text for RP-394

> Closed 2026-12-23. The 18 ideas were compared with main at 420db9ac30 and, where a paper could be named and read, with that paper. Two are
> backed and useful and go to engineering as proposals: a closeness figure for each theme return and each proposed version (Luo and others
> 2026), and a reorchestration preview that reports contour, rhythm, register and doubling separately (Le and Yang 2025). Eleven are covered by
> existing commands or panels; five are closed with the reason. No idea is attributed from a title or an abstract. Not read: two papers without
> open text. Record: `docs/lab/research-review-audit/rp394-title-leads.md`.
