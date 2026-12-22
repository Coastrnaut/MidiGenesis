# RP-543 and RP-213: are good edits refused as stale, and do three simple relations hold?

Protocol written 2026-12-22, 16:55 EST, before the first real result. Exploratory: no registered entry, no claim changes. Offline,
0 USD, no model. Nothing was listened to. Until now the scripts ran on one made-up plan only (`try/made.mgl`); what that showed
is listed under "Known before the run".

**Program.** Copy of `build-proto-a9fe87a1e0/bin/` (53 files, all equal to its SHA256SUMS). `midigenesis_ws.exe`
`1de19ec2948aa868e56053ba4ee17fe51eb1680280fc5b95ad1533b63e55c043`, `midigenesis.exe` `6bb82e9b845e34388f433646a1eebac745e00b8ff427fe6e361e98ca564517d8`.
The page names source files at commit a9fe87a1e0.
**Inputs.** The 24 plans `tests/fixtures/r6/main/songs/main-NN.mgl` and the 4 plans of `tests/fixtures/album`. Hash list `inputs.sha256`:
`31e22f8271c3143980b6b9b9def05f9fcb5e44f99664b215e1e2863d8b5129eb`. The album plans still have the hashes of the RP-213 protocol.
**Work folder** `C:/GIT/MidiGenesis-tmp/research-r/runs-14/`. Script sha256: `lib14.py` `fa810e21...`, `a_direct.py` `1a41e293...`, `c_proposals.py`
`7204d57a...`, `r_relations.py` `da0e8dd8...`, `report.py` `6e041d19...`. Every command goes to `commands.jsonl`.

## A. RP-543: two edits from the same version

**Question.** The first edit is stored, then the second arrives, still made for the old version. Is it refused, merged, or accepted with
a loss? And does the offered way out bring both edits into the song?

**Songs.** All 24 committed plans at seed 1. Places are drawn with a fixed random seed (`r14:song:kind`). A song without a fitting
place for a kind is left out of that kind and named. The case is the song.

**The usual edit** changes three notes in two bars of one pitched part: one 9 louder or softer, one half as long, one 2 semitones away.

**Kinds of pair, sorted before the run.** "Separate" means: the two edits change no common note and no common fact (tempo, lock), and
no edit changes a note under a lock that the other one sets. Separate pairs could safely go through. The script works this out again
from the two versions; a pair whose real changes disagree with this list is reported as "declared wrong".

| Separate | Touch each other |
| --- | --- |
| other track, same bars; same track, other bars; same bars, other notes; two new notes in one track | same note, other field (pitch, loudness); same note, same field |
| tempo, then notes; notes, then tempo; notes, then the plan with a new tempo | note removed, then changed; tempo and another tempo |
| track lock, then notes of another track; notes, then lock of another track | track lock, then notes of that track |
| lock of bars, then notes in other bars; notes, then lock of other bars | |
| two planted musical clashes (below) | |

Extra: the two "lock first" kinds again on a song whose plan is no longer attached, because an attached plan may matter by itself. Control: one
edit only, nothing stored before it.

**Planted musical clashes.** Each edit alone is harmless, both together clash. (1) One note in each of two parts: a consonance before and
after each single edit, 1 or 13 semitones apart after both. (2) Two bars of two parts, moved towards each other until all their notes cross.

**Ways the second edit goes in** (`studio run --script`, one program start per song):
- **A, late:** the same command with the old version id. This is the question itself.
- **B, merge:** the second edit is stored on a draft branch from the old version, then `studio branch merge`. If it is refused for a clash, again with
  `--accept-semantic` (B2). If it is refused with questions, again with the answer `plan:plan=keep_current` only (B3).
- **R, send again:** the same command with the new version id. The tempo has no edit command; it goes in as a whole score
  (`change.commit`), so sending it again must wipe out the first edit. That row is a **planted loss**: the check must report it.

**Proposals.** An AI actor needs model calls and stays open. The offline stand-in is `studio part alternatives`: the program writes two new bars for
one part as a proposal. Meanwhile the song changes: other track; other bars of the part; same bars; tempo; lock of another track; lock of that track; nothing
(control). Separate: all but "same bars" and "lock of that track". Accepting is tried with the old version id, then with the old id and `--merge-stale`, and, in a
fresh start, with the new version id. The plan is detached first by two edits that cancel out, because an attached plan blocks these
proposals (MG-4112, known). At most 24 songs; a song needs a part with an engine.

**The check.** From the three stored versions I list what each edit changed. In the result, every such change must be there and nothing
else may differ. A second reader without note numbers counts the notes; both must agree. "Loss" covers notes, tempo, metre,
key, chords, sections, motifs, part fields and locks. Other stored settings are reported apart; `merge.numbers` is the merge's own notebook and is ignored.
Refusals must leave the song as it was.

**What is counted, per kind and way:** refused although separate (over-refusal); accepted with something lost (worse), and whether the program says so;
refused although separate even on the way out. Exact 95% intervals over songs. They describe these built pairs only, not real use.

**Planted failures.** In every song a good result is damaged in five ways (first edit undone, second undone, another note changed, another note removed, second edit missing);
the check must see each and be silent on the good one. A kind sorted into the wrong class must raise "declared wrong" (done on made-up input: it does).

**Changes from the older protocol P4 (`rp-loop-d.md`):** more kinds instead of 40 pairs in each of 4 classes; 24 songs, not 160 pairs; locks and tempo are new.

## B. RP-213: three relations

The list and the expected answers are those of P2 in `rp-loop-b.md` and of `after-t6/rp213-metamorphic-residue.md`. Expected answer for all three: **no violation.**

| Relation | What is done | Must hold | Planted input that must break it |
| --- | --- | --- | --- |
| R08 | write the song as a MIDI file, read that file, write it again | second file byte-identical to the first | one note 1 tick shorter in the file that is read |
| R10 | compile with another seed | tracks with a written THEME and no ENGINE have the same notes (start, length, pitch, loudness) | one theme note 1 semitone higher |
| R12 | `mgl format`; and, apart, a comment line and an empty line added | MIDI file byte-identical | the formatted plan with the tempo 1 higher |

- Files are written with `studio snapshot --input X --seed S --format mid --out Y`; the older notes name `studio export`, which writes a folder.
- Cases: the 4 album plans at seeds 7001, 7002, 7003 (12 cases per relation; for R10 the 3 pairs of seeds). Not in P2, added here before the run: the
  24 committed plans at seed 1 (R08, R12) and seeds 1 and 2 (R10). The planted inputs run on the album cases; for R10 on all.
- Pass per relation: 0 violations and every planted input flagged. A missed planted input voids the relation. For R10 I also list whether any other track changes; if
  none does, the seed did nothing and the case says little.
- Three relations are a list, not a sample: no rate. The other nine are named with what each still needs.

## Known before the run

- **Made-up plan:** the late edit was refused for every kind. Merging brought both edits in for most kinds. It refused with a question about the plan when the target
  still had its plan, also with one edit only. It refused a lock of another track ("lock changes need kind lock_change"). It left out a lock of bars and a second
  tempo and said so. The semitone clash went through without a word; the crossed parts were held. `--merge-stale` refused the tempo pair. The three relations held.
- **By reading:** every late edit is refused by design (E60: 40 of 40). `--merge-stale` refuses when tempo, metre, key or form changed anywhere up to the
  end of the proposal, or chords in its bars (`src/workspace/stale_proposal.cpp`, `contextFindings`). The merge never takes locks of bars or the metre
  (`src/workspace/selective_merge.cpp`, MG-3563). A clash of a semitone after a merge is owed by MG-2182 AC-3.
- Each run is made twice; a difference between the two voids the result until it is explained. Run: `run1` and `run2`.
