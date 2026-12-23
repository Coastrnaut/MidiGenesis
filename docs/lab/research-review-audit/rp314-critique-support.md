# RP-314: do critiques say things that the record supports?

2026-12-23 (EST), group R70. Exploratory. The earlier review is `rp314-318-results-review.md`; it left one part open: the
rate of unsupported statements in stored critiques. No provider, build or product program is used here.

## 1. Method, fixed before any critique was read

At this point I had read the RP-314 entry, the earlier review, section 13 of `rp413-statistics-recheck.md`, the E48 result
page and file names with sizes. I had read no critique text.

**What counts as a critique.** Text or fields by a real model, a mock or the rule-based critic that say something about one
named song or candidate. A bare score, a plan, a prompt, a review of a paper or of code, and a person's verdict do not count.
A sentence by the author of a lab page about a song does not count either, unless the page says that a model wrote it as a
critique.

**Which files are open.** Only files committed under `docs/lab` and named by a result page. Closed: raw request logs,
checkpoints of paid runs, reply texts of the factory 400, and every path with a closed word in its name.

**When there is enough.** At least 10 critiques about at least 6 songs, where the notes of the song, or the record that the
critique was given, are also committed. Below that no rate is given as an answer; single results may be listed.

**One statement** is one claim about one property at one place. "Bars 1 to 8 are dense and stay on C" is two statements.
Advice ("add a rest") and praise or taste ("dull") are not statements of fact; they are counted apart.

**Verdicts.**

| Verdict | Rule |
|---|---|
| supported | The notes or the record show it. A number must be equal after rounding to the digits given. A bar range must match in full |
| contradicted | The notes or the record show something else |
| cannot be told | The property has no fixed measure, the file is missing, or the words allow both readings |

A vague word ("busy", "narrow") counts as supported or contradicted only when the statement also gives a number, a place to
compare with, or a named limit. In doubt: cannot be told.

**Numbers.** Share of each verdict per critique, then the mean over songs, with a 95% interval from 10,000 draws of whole songs
(seed 314). A random fifth of the statements (seed 314) is judged again later without looking at the first verdict.

**Two planted statements** test the rule and the note reader `rp314-critique-support/song_facts.py`. The song is
`docs/lab/songs/midi/folk_hill_road_E_s1.mid`.

| Planted statement | Truth | Must come out as |
|---|---|---|
| "The bass plays in all 64 bars and never goes above MIDI note 55." | true | supported (two statements) |
| "The drums play in all 64 bars." | false: they play in 32 | contradicted |
