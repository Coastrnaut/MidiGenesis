# Local model, DAW import, MIDI file rules and open literature links

Read on 2026-12-22 at origin/main 4ed0625108. No model, DAW, build, test or product program was run. One line per item
is in `rp-loop-y.tsv`.

| Result | Items |
|---|---|
| met | RP-311, RP-395, RP-440, RP-662 |
| duplicate | RP-219 (RP-336), RP-458 (RP-525), RP-554 (RP-344) |
| needs-run | RP-212, RP-217, RP-387 |
| owner | RP-259, RP-703 |
| not-worth-it | RP-343 |

## Real gaps

1. **The local critic has never been measured (RP-212).** A user can already ask the local model to criticise a song. We
   do not know how often it finds a real fault or reports one that is not there.
2. **99 kept AI songs have not been tried with today's build (RP-217).** We do not know whether they still compile to
   the same notes.
3. **One literature record is wrong (RP-387).** See below. No paper sentence uses the wrong numbers.
4. **The MIDI file specification is not on disk (RP-259).** S085 is only a register record. The papers say that a note-off
   does not tell which of two same-key notes it ends. That agrees with source S151 (note-off carries only key and
   velocity) and with the REAPER import that shortened such notes. It is not checked against S085. The rule probably
   belongs to the MIDI 1.0 message specification rather than the file specification, so both are needed. "RP-001" in
   this item is the MIDI Association's document number, not our item RP-001.

## Open literature links (RP-387, RP-662)

Counted from `redteam-register.json` and the matrix, not from older reports:

| Contrary links | Count |
|---|---|
| All | 546 |
| Reviewed, accepted, or named in a review file | 383 |
| Open, on live reasons | 155 |
| Open, on replaced reasons (they support nothing now, not reviewed) | 8 |

All 501 supporting links in `claim-evidence-matrix.csv` have a verdict (398 supports, 103 partial).

Of the 155 open links, 146 have a copy and all 146 hashes match the register. For each I read the cited passage and its
numbers, not the whole paper. 145 records agree with their source. `rp-loop-y-links.tsv` lists every link.

The nine without a copy are not reviewed: C01-R1 (two), C04-R1, C06-R4, C13-R3 (same work as C06-R4), C17-R2 and
C20-R1 (three).

**Stale status words.** 137 rows of `screening.csv` still say "awaiting", "pending", "unreviewed" or "re-review". None is
open: 56 have a verdict in the matrix, 79 are closed in the contrary register and 2 are excluded works.
`rp-loop-y-screening.tsv` gives the current status of each. Five of them sit in the register under another identifier of
the same work or an earlier version of it.

### The wrong record

Hajič and others 2016 (`doi:10.5281/zenodo.1418160`), Table 1, printed page 161, PDF page 5. The row for c14n reads
Spearman 0.33, Pearson 0.40, Kendall 0.25. Our record swaps the last two, and two earlier reviews repeated the swap.

Place: `docs/lab/paper/evidence/literature/C08.json`, reason C08-R4, contrary entry, field `finding`. The same text is in
`docs/lab/paper/counterarguments.md:287`.

- Old: `had the lowest agreement with human judgements of correction cost on Spearman (0.33) and Pearson (0.25) but tied TED and TEDn on Kendall tau (0.40)`
- New: `had lower agreement with human judgements of correction cost than TED and TEDn on Spearman (0.33) and Kendall tau (0.25) but tied them on Pearson (0.40)`

"Lowest" also goes, because a fourth measure in the table (Ly) scores lower on Pearson, 0.29. The papers cite the work
only for "canonical form makes differences countable" (technical-report.md:1037), which stands.

## Run protocols

**1. Local critic (RP-212), 0 USD, owner's machine.** Use the frozen design in `rp212-qwen-critique-calibration.md` with
deviation 001: 8 base songs, 6 fault types at 2 sizes plus 8 clean songs, 104 versions, 3 seeds, 312 sends. Before any
send, amend section 9 to name `studio critique s5a` as the path and record the build and the model file. Report agreement
with the planted faults and the false alarm rate on clean songs, with intervals that resample songs. Stop if the server is
not a local address. The owner must start LM Studio.

**2. Kept songs (RP-217), 0 USD, offline.** Copy the 99 plan and MIDI pairs from `MidiGenesis-out/midi` (M0 2, M1 2,
M1c 21, M2 17, M3 29, M4 28) to a scratch folder; never write in the source. With a current release build, validate and
compile each plan at its recorded seed and compare the notes with the kept MIDI. Report compiled, refused and changed, with
the first difference and the export version. A changed file is a finding, not a failure, because the export version has
moved since. This does not judge the music.

## Engineering tasks

No new one. The work found is already in MG-1254, MG-1343, MG-1367, MG-2596, MG-3835, MG-3480, MG-1091 and MG-3866.
MG-3446 is still pending although its register check is on main; engineering may want to close it.

Words searched in the engineering ledger before "no new one": qwen, local model, LM Studio, loopback, REAPER, Ableton,
Cubase, FL Studio, Logic Pro, note-off, same-pitch, traffic, uncertain, effort, thinking, coverage index, duplicate.

## Paper sentences

None of the sentences I checked in the papers is wrong. I checked only those tied to these 13 items.

## Not checked

- The nine links without a copy, the eight on replaced reasons, and any paper beyond its cited passage.
- The note-off sentence against S085.
- Whether any named test passes today; test names come from reading.
- Whether the 99 kept plans each pair with their MIDI file; I counted files only.

## Run: the 99 kept songs (RP-217; research lead, 2026-12-22 13:56 to 13:57 EST)

Build `build-proto-49b6103a98` (ungated). All 99 pairs match the hashes in their `songs/index.csv`. **All 99 compiled, none was refused; 68 gave the identical file and 31
changed.** In the 31, between 0 and 5.4% of the kept notes are gone or changed (most: M0 pop-1, then M4 ambient-1 with 3.2%): 18 songs differ only in melody, bass or
chord notes, 11 only in drums, 2 in both. The engines have changed since the paid runs; which commit did it was not traced, and nobody has listened.

**A trap for anyone who repeats this:** the column `engine_seed` in `songs/index.csv` is the number of the model's sample, not the seed the song was built with.
These songs were built with engine seed 1. My first try used the column and wrongly showed 89 changed songs. The protocol above says "recorded seed"; read it as seed 1.

Script and outputs: `C:/GIT/MidiGenesis-tmp/research-r/rp217/`.
