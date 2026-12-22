# The "write early" wording: does a song come back, and when?

**Read this first.** These lanes were run to write songs, not as a controlled trial. No cell was assigned at random. The
two wordings ran at different hours of one afternoon (2026-12-22), on different titles, and the lanes were started, stopped
and refilled by hand. A difference between groups is a description. It is not shown to be an effect of the wording.
Exploratory: no registered entry, no claim that one song is better than another, nothing was listened to, no model call
and no network use for this page. The part up to "Results" was written before any count, time or chart was tabulated for
this page. The counts listed under "Seen before" were known from the brief.

## Question

A maximum-effort request can spend its whole output limit on thinking and return no song. A second version of the prompt
tells the model to write early. How often does a song come back under each version, when does its text begin, and what do the
finished songs hold?

## Groups

Lanes in `C:/GIT/MidiGenesis-tmp/f200/`, read only:

| group | lanes | model | effort | wording | sheet (first 8 of sha256) |
|---|---|---|---|---|---|
| c | `c<number>-funk` (68) | claude-opus-5-6 | max | old | 1fc9a202 |
| w | `w<number>-funk` (141) | claude-opus-5-6 | max | "write early" | 3a46b742 |
| g | `g<number>-funk` (27) | claude-fable-5-2 | max | old | 1fc9a202 |

All three: Claude Code 2.1.355, output limit 128,000 tokens a turn, wall limit 4 h, songs recorded by commit 9ee2d6c4.
Left out: `f*`, `h*`, `m*`, `p*`, `v*`, `old-*` and `old2-*` lanes. No folder named `.private`, no blind key and no
listening folder is opened. Songs 922 to 941 belong to a blind listening pair. They are counted in totals only, and this
page names no song at all.

**Group check, done before this page (it reads no outcome).** Every planned cell (c 2,142, w 1,674, g 71) was read. With the
twelve brief fields (title, tempo, ...) taken out, each group has exactly one request text. c and g share it. The system text is the
same in all three groups.

## What differs between the texts of c and w

The brief for this work speaks of one sentence. **That is not what the files show.** The whole "HOW TO WORK" block
was rewritten; only its last step is the same. So no result here can be tied to a single sentence. The changes:

- New: "One reply has a hard limit of 128,000 tokens, thinking included. Thinking that hits the limit is lost; text you
  have written is kept. So do the work in the text, not in your head."
- Step 1, old: "Plan first, briefly, in # lines at the top". New: "Think only as long as you need to choose the pocket, the
  hook and the form. Then start writing: the plan first". The plan list gains the surprise and the ending.
- New in step 1: bar counts in the form are minimums; lengthen sections in the plan until the song lasts 2:30; "Settle that
  once, in the plan."
- New in step 2: "Work one pattern at a time: decide it, write it, go on to the next. Do not draft the whole song in your
  thinking and copy it out afterwards." An order of writing; choices weighed in short # lines; # lines may stand
  anywhere; a pattern name may be used once only.
- Step 3, old: "Before you answer, check". New: "Check each pattern as you write it, not the whole song at the end".

The new block also asks for more text (comments, longer sections). So chart length and comment share may differ because of
these requests, apart from any effect on whether a song comes back.

## Seen before this plan was written

From the brief: w 181 ended, 151 songs, 26 cut by the weekly limit, 2 lost to a safety stop, 2 at the token maximum; c 138
ended, 66 songs, 72 at the token maximum; g 56 ended, 54 songs, 2 cut. Six safety stops in w, none in c. Started at least 72
minutes before 17:19: w 77 of 79, c 66 of 138, g 49 of 49. I also opened one w cell, one c cell, one g cell and one w cell with
a safety stop to learn the file format.

## Data and definitions

1. A cell counts if its `record.json` exists and ended by 17:55 EST. A cell with a "start" but no "end" in `events.log` is
   counted apart as "open or stopped".
2. How a cell ended is read from the last `result` line of `stream.jsonl`, not from the code in the record (both are compared):
   **song** = no error, end of turn, record state `replied`; **held** = the same, but the record holds it because its pieces could not
   be joined; **token maximum**, **weekly limit** (status 429), **safety stop** (stop reason `refusal`); **other**.
3. A *turn* is one request. When a turn reaches 128,000 tokens Claude Code asks the model to carry on, up to a few times.
4. *Text begins* = the time stamp of the last thinking block before the first text block (the text follows at once); if there is no
   thinking block, the start of that turn. The stream has no time inside a text block, so the first line after the plan
   comments can only be placed by its share of the characters. That is labelled an estimate.
5. *Share of the run* = (text begins - start) / (end - start). *Thinking before text* = estimated thinking tokens reported
   by the stream up to that point.
6. *In pieces* = text blocks in more than one turn.
7. Output tokens and thinking tokens are the totals of the `result` line. Minutes are record end minus record start.
8. *Chart* = `joined.txt` if it exists, else `reply.txt`.

## Tables

- **T1 Outcomes**, all ended cells, per group; record code against the ending in the stream.
- **T2 Main figure**: only cells started at least 72 minutes before the first weekly-limit refusal, so that no cell is missing because
  it was slow. Songs / cells with exact 95% intervals (Clopper-Pearson). The intervals treat cells as independent; cells of one
  lane and one hour are not, so they are too narrow. The 72 minutes are checked against the longest c run; if a longer run
  exists, T2 is repeated with that margin.
- **T3 Start time**: outcomes by hour of start for each group. If c and w both started cells in the same hour, those hours
  are compared alone. With fewer than 10 cells of either group in shared hours the answer is "not estimable". Also: did the share of c songs
  change over its own hours, and did tokens per minute differ by hour? Whether a brief ran in both c and w (same
  brief hash) is checked; such pairs are listed as counts.
- **T4 Timing**, songs only and all cells of T2: text begins (minutes, share, thinking before it), turns, pieces, minutes, tokens,
  characters. A cell without text is "never" and ranks last in a median.
- **T5 Contents** of the songs: bars, tempo, metre, length, tracks with notes, patterns (new and copies), notes, notes written out,
  sections, sections that use a pattern with "hook" in its name ("not named" if none), comment share. Median and
  quartiles. The briefs set tempo, metre and most of the form, so brief tempo, metre and bars are tabulated beside them.
- **T6 Safety stops**: minute, what stood before, what came after, and the reason the service itself gave. No cause is claimed.

*Notes written out* = notes standing in pattern lines (repeat signs expanded, chords counted by note, copies count only
their new lines). Divided by the notes in the MIDI file it says how much of what sounds was written by hand; the rest comes from
repeated patterns, copies and derived lanes. MIDI by `midi-export FILE --dialect funk --out OUT.mid` on copies, from
`build-proto-37b6567bed` (checked against its SHA256SUMS; `midigenesis.exe` sha256 below).

## Rules

- No pass mark: this is a description. The one yes/no: do the counts "seen before" come out again? A difference is listed.
- "Can start time explain the difference?" may be answered "yes", "no" or "not estimable"; "no" needs shared hours with at least 10 cells
  of each group.
- Planted failures the scripts must catch on made-up input before the run: a cell with the other group's text; one stream for each kind of ending;
  a song in two pieces; text without a thinking block; a chart in which each pattern sounds once (written notes must equal MIDI notes)
  and one in which a pattern sounds four times.
- Everything is run twice, into new folders, and compared by hash.
- An extra look after the results is labelled "not planned".

## Scripts and programs

Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-21/`; output stays there. The planted failures were all caught on made-up input
(`toytest.py`, 13 of 13 checks: seven endings, wrong text, text times, pieces, stops, open cell, written notes against MIDI notes).
Times come from the stream's own time stamps. sha256:

- `cells.py` `7c1b65259d6b7f4aca0676c22d1da89a83e9dbc5c0cd216aa461641f1f866145`
- `charts.py` `effc51cd1536579386cc201d6e0ede4373b27fc34ce9e4be6745b92fc8db84ae`
- `tables.py` `c666d6705c75f7a2665fc069edc4cf099298d2c3563d2b06fd090a8110efcd6b`
- `groups.py` `8a0380d9c2ca505493a4bf1228fb8bbf6e76f68bdf32c1622f84c283ec7885b7`
- `toytest.py` `ea065a79f40073ad375257a6908e4581dc0f8086fb2731dd1fd2ad845435f43f`
- `midigenesis.exe` `728a4267b6fa8a004d562ab7742201e90dfa39c94533335e8a7a34da087f81b6`

## Results

(not yet run)
