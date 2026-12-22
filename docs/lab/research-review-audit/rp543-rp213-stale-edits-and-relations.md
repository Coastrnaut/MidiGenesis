# RP-543 and RP-213: are good edits refused as stale, and do three simple relations hold?

Protocol written 2026-12-22, 16:53 EST, before the first real result. Exploratory: no registered entry, no claim changes. Offline,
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

# Results (runs 16:53 to 17:13 EST, written after both)

Both runs gave the same answers: 277 stored answers and MIDI files compared, none differs. In all 24 songs every planted damage was
found and the good result passed. No pair was in the wrong class. The two readers never disagreed. No refusal changed a song.

## A. RP-543

**The late edit (way A) is always refused.** 354 of 354 separate pairs and 120 of 120 touching pairs, `ws.service.stale`, in each of 24
songs (24/24, 95% interval 0.858 to 1). The control, one edit with the right version id, went in in 24 of 24. So no late edit was accepted
and nothing was lost; every separate pair is an over-refusal. This is by design; it is no rate for real use.

**The way out: a draft and `branch merge`.** Songs, of 24 (crossed parts: 18, six songs have no place for it). "Both" = both edits complete, nothing else changed.

| Kind | Merge as it is | With the offered answer |
| --- | --- | --- |
| other track | 23 both, 1 held for a clash | both with `--accept-semantic` |
| other bars | 19 both, 5 held | same |
| same bars, other notes | 22 both, 2 held | same |
| two new notes | 15 both, 9 held | same |
| tempo, then notes | 23 both, 1 held | same |
| notes, then tempo | 24 both | |
| lock of bars, then other bars (with or without plan) | 22 both, 2 held | same |
| track lock, then other track, no plan | 23 both, 1 held | same |
| track lock, then other track, plan attached | **0; 24 stopped by a question about the plan** | 23 both with `plan:plan=keep_current`; 1 then held for a clash |
| notes, then plan with a new tempo | **0; same question** | 24 both (notes and tempo; the new plan text is dropped) |
| notes, then lock of another track | **0; 24 refused `ws.service.locked`** | **no answer helps** |
| notes, then lock of other bars | **24 accepted, the lock is lost**; the report names it | no answer offered |
| same note (2 kinds); note removed, then changed | 72 of 72 refused, note named | right |
| tempo and another tempo | 24 accepted, the second is left out; the report names it | |
| track lock, then that track | 24 refused, the locked notes named | right |
| clash: crossed parts | 18 of 18 held and named | both with `--accept-semantic` |
| clash: semitone | **22 accepted without a word**; 2 held for another finding | |

- Over the 13 separate kinds without a planted clash (312 pairs): 193 both, 48 plan question, 24 lock refused, 24 lock left out, 23 held for a clash. Kinds
  were chosen by me, so this total is no rate.
- **All 23 clash holds come from the second edit alone.** The same clash is there when that edit is merged into the old version (15 songs). None comes from
  the two edits meeting. `edit apply` stores the same edit without asking.
- **The plan question comes from the attached plan, not from the lock.** It is also asked with one edit only (control, 24 of 24).
- **Send again with the new version id (way R):** both edits in for every separate pair, with two exceptions. The plan is refused (`ws.plan.replace`, 24 of 24). The tempo
  sent as an old whole score wiped out the first edit in 24 of 24, with exit 0: my planted loss, seen by the check. For the same note and
  field, or a second tempo, the later value wins, also with exit 0. Warnings of these commands were not kept.

**Proposals (program-made bars, plan detached).**

| The song changed meanwhile | Old id | `--merge-stale` | New id |
| --- | --- | --- | --- |
| other track | 24 refused | 23 both, 1 refused for a clash (main-14) | 24 both |
| other bars | 24 refused | 24 both | 24 both |
| tempo | 24 refused | **24 refused** (`ws.proposal.context_stale`) | 24 both |
| lock of another track | 24 refused | 24 both | 24 both |
| same bars | 24 refused | 24 refused | 24 refused |
| lock of that track | 24 refused | 24 refused | 24 refused |

- The new id is no wiser choice: accepting with it does not look for clashes and does not name them (`src/workspace/merge_action.cpp`, `if (!promote)`).
  main-14 shows it: held with `--merge-stale`, in with the new id. One case; the rest is by reading.
- In 167 of 167 accepted proposals with a newer edit, and in 24 of 24 controls without one, the song loses the record of which engine wrote the new bars (`engines.bars.N`).

## B. RP-213

| Relation | Album (12) | 24 plans, added | Planted input flagged |
| --- | --- | --- | --- |
| R08 write, read, write | 0 violations | 0 of 24 | 12 of 12 |
| R10 another seed, themes unchanged | 0 | 0 of 24 | 36 of 36 |
| R12 format; comment and empty line | 0 and 0 | 0 and 0 of 24 | 12 of 12 |

- R10: in 5 of the 24 plans (10, 12, 22, 23, 24) no other track changes either, so those cases say little. In the other 19 and all 12 album pairs one does.
- **R08 starts at the file, not at the song (not planned).** The first file has shorter notes than the song in 5 of 36 cases: 02_long_watch (15, 12, 18
  pad notes), main-13 (5), main-15 (11). Such a pad starts a pitch again while it still sounds. The number of notes stays the same.
- My extra check "the planted file differs in one note by one tick" first said no for 02_long_watch, because it compared with the song. Compared with
  the first file (`extra.py`, `76032bc6...`, not planned) it says yes in 12 of 12. The planned check (bytes differ) was right from the start.
- The nine others were not run: R01 (loudness), R02 (order inside a tick), R05 (inversion), R06 (backwards): a script that changes the notes, plus a scoring run over
  all measures with a list of which measure must hold. R03 (960 ticks), R04 (format 0 and 1), R07 (empty track): a script that rewrites the file, and the same
  scoring. R09 (new bars beside locks): one more harness step that edits a locked note. R11 (section twice): an error bound written per measure. NC1 needs the same scoring run.

## Product faults (all seen in both runs)

1. **A draft that locks a track cannot be merged, and the preview says it can.** `midigenesis_ws merge DIR --from DRAFT --into BRANCH --json` lists no conflict and `taken: track:3`;
   the same with `--base TOKEN --apply` exits 7, "lock changes need kind lock_change". Source: `src/workspace/service.cpp:613-614`, reached from `commitMerge`
   (`selective_merge.cpp:965`), which the studio window also calls (`src/gui/document.cpp:836`; window not run). MG-3563 (pass) promises
   that locks are kept, offered or named. Preview and message tried once by hand (main-04), refusal in 24 songs twice.
2. **A hand edit on a draft raises a plan question though the target never changed.** `studio branch merge --branch main --from DRAFT`: `plan_not_merged`, `selective_merge.cpp:829`. Same
   cause as MG-4112, which names only accepted parts; its acceptance should also cover `branch merge`.
3. **`--merge-stale` refuses any proposal after a tempo change anywhere before its end**, `src/workspace/stale_proposal.cpp:137-139`. Notes are stored in ticks, so a tempo
   change moves none. It is one rule with the metre, where refusing makes sense. Belongs to MG-2169 (pending).
4. **Accepting with the new version id skips the clash check** (see above). Related: MG-1240 (pending). A line in the answer would do.
5. **The engine record of accepted bars is dropped** when the song has no plan: `mergedEngineBars` gives up without a plan, and the list of parts left out has no entry for it
   (`selective_merge.cpp`, by reading). What later commands do without it was not checked.
6. Known, seen again: a semitone clash after a merge is not named (MG-2182 AC-3). Locks of bars are left out and named (MG-3563).

## Sentences in the papers

- `manuscript.md:375-377` and `:438`: "a three-way merge whose behaviour under interleaved editing is untested". Proposed: "a three-way merge. In a built test on 24 songs it brought
  both edits in for most pairs that share no note, sometimes only after a question, and refused every pair on the same note; it could not bring in a track lock, left out a lock of bars with a notice, and did not
  see a planted semitone clash (RP-543)."
- `manuscript.md:438`: "False refusals were not measured here". Proposed: "By design every late edit is refused, also a separate one (E60: 40 of 40; RP-543: 354 of 354 built pairs). A rate in real use is unmeasured."
- `technical-report.md:1885-1886` and `:2035` say that X4 has no late edit without a conflict and that one should be added. True of X4. Proposed addition: "RP-543 later sent 354; all were refused."
- `assertionoutline.md:347` and `:391` (already noted in `rp-loop-d.md`) call that rate unmeasured. Same addition.

## What stays open

- The AI actor and real parallel work: they need model calls. Real edits: these pairs are built, so no rate for real use follows.
- Album plans were not used in part A. The studio window was not run. Chord, key, metre and section edits as the first or second edit were not tried.
- A merge that needs both answers at once (plan question and clash, main-02 and control main-19) was not tried with both.
- RP-213: nine relations, and no bound for other plans.
