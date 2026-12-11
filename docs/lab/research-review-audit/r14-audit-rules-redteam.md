# R14 audit rules: red team

Status: independent red team of [r14-audit-rules.md](r14-audit-rules.md) (research/paper 85b29e809), 2026-12-09.
Read against [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) (b889f1ced),
[r14-brief-authoring.md](r14-brief-authoring.md) and [r14-example-validation.md](r14-example-validation.md). Nothing
was registered, spent or downloaded. out/, the holdout, its backup and MidiGenesis-out were not opened or searched.
The only tool call outside the scratchpad was the offline MCP `mgl_format` on the kit's own example (block order check).

Evidence: scratch scripts run with `python -I` (Python 3.12.10, standard library only, no repo import), kept in the
session scratchpad and not committed. Each re-implements the rules as written in the audit file. Where the file is
ambiguous, the choice made is stated. Every melody and text below was written for this file, except one public-domain
hymn tune phrase (19th century) used as a stepwise test case.

| Script | Tests | sha256 |
|---|---|---|
| `t.py` | T1-T3 attacks | `7fe408bc5dfca1997425f4b315f26e2f4e95dae6284b78e9f1e76d02f168b0ab` |
| `t2.py` | short-request pairs | `a50ef7e0668e39a4a0c5d85ef7f33b0368bbe57bda06d064235c5077072053c9` |
| `m1.py` | M1 attacks | `19eaf4d402d4dcc602bc41b15595e10d1383c18ad9ee5755757260497f3044ed` |
| `m1fix.py` | a tested M1 fix | `d242b7e9b818f7d7cc6af87cb84fea656dab2084a9d5ba67e2dbcc2e3fa50c11` |
| `m2.py` | M2a/M2b with bridging and E1-E3 | `129384e4705d2ef02ed6dc65f53daa1726cabaf20621f320ab2f53cca6aa6c26` |
| `m2cases.py` | M2 attack cases | `11bbf3743ef2119e48770ddc1848729f807eb8c3876801d21d3f64b88c774259` |
| `base.py` | chance baselines | `56fa3286b19774c047119f75763364559d37b22071014cb0b46bcd5621d56181` |
| `base2.py` | rhythm-cell baseline | `011ad333205908c442bdbea0545455c452240600a58458cc4237d03dc19d5f64` |
| `inv.py` | fingerprint hash inversion | `9c4789d3b31778088f1b24ccd18690ba027f0e4cbe2ea6b5bbf3320e00020e1b` |

Severity: **blocker** = fix before the rules file is frozen in B4 (it cannot change after the first audit);
**major** = a real copy escapes, an honest brief is routinely hard-flagged, or information leaks; **minor** = wording,
staleness or a narrow case.

Counts: **2 blockers, 10 majors, 11 minors.**

## Blockers

### RT-B1. The M2a hard line rests on a baseline that is not conservative

Claim (2.3): 0 of 179,700 random-walk pairs shared an M2a fingerprint, so one shared fingerprint is a hard flag.
The walk "overstates chance matches".

Failing case. The zero comes from the walk's note values: each is drawn independently from several values, so the
duration-ratio part of the token almost never repeats. Real themes reuse a few rhythm cells (even eighths, even
quarters, dotted quarter plus eighth). Same pitch walk, only the rhythm changed to such cells (400 themes, 79,800
pairs):

| Generator | Notes | M2a pairs sharing | per pair | expected hard flags at 210 briefs, one theme each (21,945 pairs) |
|---|---|---|---|---|
| walk, iid note values (as the file) | 6-16 | 0 | 0 | 0 |
| walk pitches, rhythm cells | 6-16 | 20 | 2.5 × 10^-4 | about 5 |
| walk pitches, rhythm cells | 16-32 | 158 | 2.0 × 10^-3 | about 43 |
| chord-tone and neighbour figures, rhythm cells | 6-16 | 69 | 8.7 × 10^-4 | about 19 |
| same | 24-40 | 929 | 1.2 × 10^-2 | about 255 |

Concrete pair: two honest themes, 1-3-5-6-5-3 in even quarters, one in C and one in F (C4 E4 G4 A4 G4 E4 vs F4 A4 C5
D5 C5 A4). Not exempt (the turn with a step breaks E3, the leaps break E1). Shared M2a 1 and M2b 1: hard flag, and
section 6.1 allows no KEEP for M2a between briefs.

Also, the direction of bias is argued, not shown. Real melodies share idioms (arpeggio plus neighbour, sequences)
that an independent-step walk lacks. My own walk gives an M2b pair rate of 2.8 × 10^-3 against the file's 2.06 ×
10^-4, so the rate depends on walk parameters that are not stated and a script that is not committed.

Proposed change.
- M2a between briefs becomes a review flag with `K1-chance` allowed, unless the shared material is long: hard only
  when shared fingerprints chain into a common run of at least 8 notes (3 overlapping windows).
- Calibrate the lines before the freeze on material with real rhythm: the R04 pilot and dev briefs plus an internal
  split of an approved public-domain corpus (corpus vs corpus rate for unrelated tunes). State the generator fully in
  the file (every parameter) and keep the script beside the evidence, so anyone can re-derive the rates.
- Drop the word "conservative" unless that calibration shows it.

### RT-B2. Batches of 15 do not fit the protocol's slot order and tranches

The audit file (4.2) balances genre per batch of 15 (5 `track`, 5 `section`, 5 `region`), defines a tranche as a whole
number of batches, and cites the kit 6.2 order (included briefs sorted by `brief_sha256`, then permuted). The protocol
(9.1, rev 2026-12-09b) and option3 5.1 now use a different design: an authoring seed numbers 210 slots before writing
and assigns scope kinds "in about equal thirds per block of 10". Tranche 1 is slots 1-140, tranche 2 slots 141-210.
F2 takes the first n included briefs in slot order.

Failing case. Tranche 1 has 140 slots: 140 / 15 = 9.33 batches, so it is not a whole number of batches. A block of 10
holds 4/3/3 scope kinds, so "at most 1 per genre among the 5 of one scope kind" has no batch to apply to. The 13.3%
bound holds only for unions of whole batches, and no F2 prefix is one. The 4% target counts (8 of 195, 6 of 130) use
the old set sizes. Section 1 "which brief acts" uses intake number, while the protocol order is slot number.

Proposed change. Rewrite 4.2 on the slot design before the freeze: the authoring seed also assigns each slot a genre
(and, if wanted, a key family and metre), so balance holds by construction for every prefix of slots, and no brief
bounces at intake for its genre. Use slot number, not intake number, wherever an order is needed. Recompute the
targets for 140 and 210.

## Majors

### RT-M1. M1 misses a transposed copy and a copy with the tracks reordered

M1 compares absolute chord symbols, pitches and registers, and renames names by order of first appearance.
`mgl format` keeps the authored order of TRACK blocks (checked with MCP `mgl_format`: tracks stayed in the order
DRUMS, PAD, BASS, LEAD, KEYS).

| Pair against the kit 1.4 plan | M1 as defined |
|---|---|
| exact copy, TRACK blocks reordered, HARMONY blocks swapped | 43/111 = 0.3874 (no flag) |
| exact copy transposed +2 (key, chords, registers, theme), names kept | 30/124 = 0.2419 (no flag) |
| same plus tempo 90 and two programs changed | 28/126 = 0.2222 (no flag) |
| independent plan, common pop layout (reference) | 26/127 = 0.2047 |

A transposed copy scores like an independent plan. If the copied plan has no THEME of 6+ notes and no 8-cell
HARMONY, nothing else catches it (M4 differs in key).

Also, the rule "declared right after SECTION, HARMONY, THEME or TRACK" also fires on references (`HARMONY main` inside
a SECTION, `THEME HOOK` inside a TRACK). Ports may number differently.

Proposed change (tested). Before tokenising: write pitches, registers and chord roots relative to the KEY tonic;
drop KEY itself; sort TRACK blocks by (ROLE, CHANNEL); replace every declared name by one token `N`. Results: reorder
copy 0.7882, transposed copy 0.8765, transposed with tempo and programs changed 0.6889, independent plan 0.1527.
Say "first appearance anywhere" if positional renaming is kept.

### RT-M2. M3 is defeated by one prepended chord, by splitting a HARMONY, or by adding sevenths

Tokens are root intervals from the first chord of each HARMONY, and runs are found inside one HARMONY.

Failing cases.
- A = {Dm | G | C | Am | F | Bb | Gm | A7}; B = A with Am prepended, same key. Every token of B is shifted by 5
  semitones against A's reference, so the shared run is 0 cells, not 8.
- The same 8 bars written as two 4-bar HARMONY blocks used by consecutive sections: no HARMONY reaches 8 cells.
- The same 8 chords with each triad written as a seventh (C to Cmaj7, Am to Am7): quality tokens differ, run 0.

Proposed change. Token = (root interval from the KEY tonic, quality class reduced to major, minor, diminished,
augmented); or successive root motion, which needs no reference. Expand the song's harmony timeline (sections in
order) instead of each HARMONY block. Keep H1 on the reduced tokens.

### RT-M3. E1 and E2 exempt whole well-known melodies, and such themes are never read

E1 exempts any window with all steps ≤ 2 semitones and at most one turn.

Failing cases.
- The first 15-note phrase of a public-domain hymn tune (E4 E4 F4 G4 G4 F4 E4 D4 C4 C4 D4 E4 E4 D4 D4): 10 windows,
  10 exempt, 0 fingerprints. Its second phrase: 9 of 10 exempt. A brief whose THEME is that phrase is invisible to
  M2 and to the corpus check.
- E2 exempts any two-pitch-class window whatever its rhythm. A famous semitone two-note film ostinato is exempt
  (8 notes, 3 windows, 0 fingerprints), and `film` is a genre label.
- Section 2.3 sends only themes under 6 notes to the custodian's read. A long theme with every window exempt gets
  no fingerprint and no read.

Proposed change. (a) Report every theme with zero non-exempt windows, and read it like a short theme. (b) Apply
E1-E3 to M2b only; for M2a keep exempt windows unless the rhythm is even (all ratios 1). (c) Add one unexempted long
fingerprint per theme: the first 10 notes after bridging, M2a tokens, review tier.

### RT-M4. One ornament defeats both M2a and M2b

The file names "changes one interval" and "a rest over 1/2" as known gaps. Common variation edits are wider. Each of
these HOOK copies shares 0 M2a and 0 M2b fingerprints with HOOK:
- one passing note added (E5 D5 C5 B4, rest, G4 A4 B4);
- one note split into two repeated notes (B4 3/8 to B4 1/4 + B4 1/8);
- one note moved by an octave (G4 to G5);
- HOOK split into two THEMEs of three notes each (chains do not cross THEMEs);
- the rest made a dotted half (3/4), one bar of 3/4.

Proposed change. Add a review-tier M2c: merge repeated same-pitch notes, fold intervals to the range -6..+6 (octave
moves vanish), and match 6-of-7 skip-grams (one inserted note tolerated). Chain THEMEs in the order a track plays
them. Make the rest bound one bar of the brief's metre, not a fixed half note, or state the 3/4 and 6/8 gap.

### RT-M5. T3 hard-flags short honest edit requests

A10 may be 10 words. Masking turns most of a short request into shared tokens. Pairs written as two different
authors would plausibly write them:

| Pair | T3 (T1 / T2) | Result |
|---|---|---|
| "Keep the bass between E2 and E3 in bars 5 to 8, and make it busier." vs "Keep the lead between C4 and C5 in bars 13 to 16, and make it busier." | 9/15 = 0.60 / 59/81 = 0.7284 | hard flag |
| "Make the last section eight bars long and end it in A minor." vs "... six bars long and end it in D major." | 3/13 / 37/59 = 0.6271 | hard flag |
| "In bars 9 to 12, move the organ up so it stays between C4 and C5." vs "In bars 5 to 8, move the guitar down so it stays between E2 and E3." | 6/18 / 52/85 = 0.6118 | hard flag |

The kit (1.1 A10) requires the scope and every check target in plain musical words, so short requests converge on
the same frame. AR-T5 and AR-T7 tested only long texts. Hard flags allow no KEEP, so authors are pushed to pad their
requests, which changes the A10 distribution the study measures.

Proposed change. T3 on A10 alone is a review flag (KEEP with a new `K4-shared-frame` code). T3 stays hard on A1 and on
A1 + A10. Or: T3 is evaluated only when both masked texts have at least 20 words.

### RT-M6. The M5 phrase list hard-flags plain wording and misses easy evasions

Over-flags (hard, REVISE only):
- A10 for a PROGRAM check: "Make the pad sound like a string section." ("sound like").
- "Remix the chorus so the bass is busier." ("remix").
- A1: "The theme from the intro comes back in the outro." ("theme from").

Misses:
- Lower case: "a groove a bit like marlo venn" (invented name) has no capital word and no listed phrase.
- Whitelisted declared names: with `THEME MARLO` declared, "the Marlo hook returns" passes, because the brief's own
  declared names are on the allowed list. A song title as a THEME or TRACK name passes the same way.
- Unlisted phrasings: "in the vein of", "reminiscent of", "a la", "nod to", scene and label words.

Proposed change. Move "sound like", "sounds like", "remix", "theme from" and "feat" to review. Screen declared names
themselves (review) instead of whitelisting them. State that the custodian's read covers lower-case names. Add the
unlisted phrases at review tier.

### RT-M7. The corpus check will flood the custodian and covers the wrong genres

A corpus match is always review. Corpus themes are long. With the M2b per-pair rates above for 24-40-note themes
(5 × 10^-2 for the walk, 1.25 × 10^-1 for idiomatic figures), one brief theme against a corpus of several thousand
folk tunes gives hundreds of M2b matches per brief. `K1-chance` then becomes a stamp, not a judgement. Meanwhile the
only approved sources would be folk, classical and old song melodies. The highest copy risk (pop, rock, film hooks)
has no corpus at all.

Proposed change. Against corpora, use M2a only, on windows of at least 8 notes, with a line set from the corpus's own
internal unrelated-pair rate (target: under 1 expected chance match per 50 briefs). The report states, per genre,
that no corpus covers it where that is so.

### RT-M8. KEEP conflicts with the protocol's inclusion rule and replace-only wording

Protocol section 6 rule 5 excludes a brief with "no overlap flag" failing. A KEEP leaves a raised flag on the brief.
Read literally, every KEEP brief is excluded at inclusion, after sealing. Protocol 9.3 also says a flagged brief "is
replaced by a fresh one", which rules out REVISE and KEEP. The kit (3.3, 3.5) still says the later brief is replaced.

Proposed change. Define "open flag" = a flag with no disposition. Change protocol rule 5 to "no open overlap flag"
and 9.3 to name the rules file's three dispositions. Fix kit 3.3 and 3.5 to point to the rules file.

### RT-M9. Fingerprint hashes leak the melody

Section 6.3 puts `fingerprint_sha256` (sha256 of five tokens) into B11 and the tranche manifest. Kit section 4 lets
research see "hashes". An M2b token string is five small integers. `inv.py` recovers HOOK's bridged contour
(-2 -3 -4 +2 +2) from its sha256 in 7.3 s by trying every interval in -12..+12 (4,052,240 tries). M2a adds a ratio
from a small set, which slows this only modestly. `match_sha256` of an RC1 holdout item, next to a T value, also
tells the reader which holdout prompt a withheld brief resembles, if item hashes are known elsewhere.

Proposed change. Use HMAC-SHA256 with a key held by the custodian alone for `fingerprint_sha256` and `match_sha256`,
or keep both only in the custodian's encrypted log, never in B11 or the manifest. State in kit section 4 that research
sees no per-brief overlap field.

### RT-M10. A flag found after a tranche is sealed has no lawful disposition

REVISE and REPLACE change `brief_sha256`, which a sealed tranche has already committed. Three routes produce such
flags: the full-set audit before the root seal (kit 5.1 step 8), a corpus approved at P05 after tranche 1 is sealed,
and a later rules version.

Failing case. Tranche 1 sealed with no corpus. A corpus is approved. The full-set audit finds an M2a corpus match in a
tranche-1 brief. The rules offer only actions that break the tranche hash.

Proposed change. Between sealed briefs, or a sealed brief and a newly approved source, the only disposition is
exclusion under inclusion rule 5, decided before registration and logged, with no edit. A corpus not approved before
the first tranche audit is not used for any tranche.

## Minors

- **RT-m1. Mask regex has no word boundaries and misses number words.** "the 8 bar chorus" masks to "thnotex bar
  chorus"; "a 12 bar blues" to "notexnumx bar blues"; "with a major lift" to "keyx lift". Spelled numbers ("one
  hundred and twelve beats") and "in the key of G" are not masked (the spelled-out jig formula still flags, but only
  on T2 at 0.542 and T3b at 0.633). Change: add `\b` boundaries, a number-word mask and "key of X".
- **RT-m2. Order of work is not a total order.** "By value from high to low" compares Jaccard values, counts and
  booleans within the hard tier. In a chain A~B, B~C (A not ~C), resolving B~C first makes both B and C change;
  resolving A~B first may clear B~C. Change: order by (tier, fixed code order, value, lower slot number of the pair,
  higher slot number), and say that a revision clears every flag it no longer raises.
- **RT-m3. Flag codes leak other briefs' content to authors.** An `M4` flag tells an author that another brief has
  their exact genre, key, metre, form, scope kind and checks. Repeated REVISE lets an author probe M2 and T values.
  Change: for M3 and M4, the custodian gives a change instruction only; cap REVISE at two rounds, then REPLACE.
- **RT-m4. K1 needs the author to recognise a tune they are never shown.** Section 6.2 forbids showing any corpus
  item, even a public-domain one. Change: the custodian may show the public-domain corpus item; for brief matches,
  recognition is the custodian's alone.
- **RT-m5. The M5 allowed list is open** ("for example, Latin, English"), so the capital-word result depends on who
  applies it. Change: a closed list in an appendix, hashed with the file.
- **RT-m6. Light-edit copies pass T1-T3.** Filler words added to the base text: T2 110/231 = 0.4762. Six words
  swapped for synonyms: T2 95/211 = 0.4502. The file says T1-T3 are not proof, but its margin claim ("every copy
  ≥ 0.535") rests only on its own plants. Change: add a review-tier word 3-gram containment measure (shared / smaller
  set ≥ 0.5).
- **RT-m7. Corpus licence notes need three more points.** OpenEWLD comes from Wikifonia lead sheets. Wikifonia closed
  over licensing, and a transcription's rights are separate from the tune's public-domain status. "Public domain"
  differs by country (life plus 70 years in the EU, publication date in the US). Mutopia is mostly polyphonic, and M2
  is undefined on polyphony without a voice rule. Reading kern, EsAC, ABC or MusicXML also needs parsers that the D9
  tool row does not include. The file marks every status unverified, which is right.
- **RT-m8. Stale text elsewhere.** Kit 1.4 still says HOOK has no M2 fingerprint and the audit rests on the read
  for it (the rules now fix this). Kit 3.3 M2 still says rests break the chain. The 4% target uses 195/130.
- **RT-m9. Authors may see a source they are flagged against.** Kit section 4 lets authors read `docs/mgl/`, and
  `docs/mgl/grammar.md` examples are an M1 source. If the kit 1.4 example becomes a dev brief, authors who adapt the
  template example are flagged too. Change: tell authors not to adapt any grammar or kit example.
- **RT-m10. The rules file is in the repository.** Its notes show how to evade ("changing a few more words than four
  in 29 may pass"). Change: state whether authors may read it. If the repository is public, assume they can.
- **RT-m11. The tool may deviate from the frozen rules.** Section 8 lets a differing port value be "explained and
  recorded". That lets the tool, not the file, define the measure. The baseline script is also uncommitted, so the
  thresholds cannot be re-derived. Change: any golden mismatch is a tool bug or a new rules version, never a
  recorded difference. Keep the baseline script and its full parameters beside the evidence.

## What holds

- Exact integer tests, `n/a` for empty sets and the tie rule at 0.50 are clear and port-safe.
- Rest bridging plus M2b does catch the kit's HOOK in the planted forms listed (my re-implementation agrees on
  AR-M2a..e, h and the generic cases tested).
- The text margin for long A1 texts (independent ≤ 0.16 on the file's plants) is plausible. The problems are short
  A10s (RT-M5) and light edits (RT-m6).
- Excluding Lakh-style transcriptions of popular songs is the right default.
