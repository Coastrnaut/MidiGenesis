# R14 audit rules: the custodian's overlap audit (measures, thresholds, exemptions, genres, dispositions)

Status: research item R14 of [study400-readiness.md](study400-readiness.md), 2026-12-09, research/paper worktree.
This is the "audit's rules file" named in [r14-brief-authoring.md](r14-brief-authoring.md) section 3.3 (pin
ff1444ba3). It turns the kit's proposed thresholds into fixed rules, closes the M2 short-run gap, adds the
generic-material exemption, fixes the genre list and states what the custodian does on a flag. It registers nothing,
allocates no MG id and spends nothing. No run output was read. out/, the holdout, its backup and MidiGenesis-out were
not opened or searched. No corpus was downloaded. No music was copied: every melody and text below was written for
this file or the kit.

Once the custodian records this file's sha256 in B4 (kit section 5.1 step 1), it is frozen. It is never changed after
the first tranche is audited. A later change needs a new rules version before any audit, and the report names both.

## 0. Evidence: the scratch script

All values below come from one scratch script, run with `python -I` (Python 3.12.10), standard library only, no repo
import. It is kept in the session scratchpad and is not committed.

| Item | sha256 |
|---|---|
| Script `rules.py` | `baaefb523f127654b47f496e58d38a343be9eb4f394bb2788942961174971553` |
| Its full output `out.txt` | `91bf43b57181440f5046564d8e7023c825b19c64c2831ce6c3ecf5104f1aa218` |

It recomputes the kit's OA-1..OA-7 with the same values as kit section 3.2. It adds planted pairs named AR-*. It also
runs a random-theme baseline for M2: 600 themes from a fixed seed (1402), so 179,700 pairs. Each theme is a random walk
in a major scale, 6-16 notes, mostly steps with some leaps, random note values and a 15% chance of a rest before a
note. This walk is a crude, conservative stand-in for author themes: it is narrower and more step-heavy than real
melodies, so it overstates chance matches. Every Jaccard value is printed as intersection / union.

## 1. Common rules

- **Pairs compared.** Every new brief against every other brief in the set (all tranches) and against every source in
  kit section 3.1. A brief is never compared with itself. Two themes or two texts of the same brief are not compared.
- **Exact comparison.** Every threshold is a rational test in integers. For Jaccard "≥ 0.50" means 2 × |A ∩ B| ≥
  |A ∪ B|. A value exactly at a threshold flags.
- **Undefined values.** A measure with an empty n-gram set on either side is "not evaluated" for that pair. It is
  logged as `n/a`, never as 0 and never as a flag.
- **Which brief acts.** For a brief-brief flag, the brief with the later custodian intake number acts. Intake numbers
  are serial, so there is no tie. B1 is random and is never used for this. For a flag against an outside source, the
  brief acts.
- **Order of work.** The tool lists all flags of a run. The custodian resolves them by measure tier (hard flags first,
  section 6), then by value from high to low, then by intake number. A revised or new brief is audited again against
  everything before the tranche can seal. A tranche seals only when no hard flag is open.
- **Counting.** Fingerprints and n-grams are sets. A repeat inside one brief counts once.

## 2. Measures, thresholds and planted pairs

### 2.1 Text measures T1-T4 (A1, A10, and A1 + A10, each compared separately)

Normalise: Unicode NFKC, lower case, every character not a-z or 0-9 replaced by a space, spaces collapsed.

| Measure | Definition | Threshold |
|---|---|---|
| T1 | Jaccard of the sets of word 5-grams | ≥ 0.50 flags. Not evaluated if a text has under 5 words |
| T2 | Jaccard of the sets of character 8-grams of the normalised string, spaces included | ≥ 0.50 flags |
| T3 | T1 and T2 after masking. In the normalised text, replace each key name (`[a-g]b?( sharp| flat)? (major|minor)`) by `keyx`; then each note name with an octave (`[a-g]b?( sharp| flat)? ?[0-9]`) by `notex`; then each run of digits by `numx` | Either masked value ≥ 0.50 flags |
| T4 | The normalised A1 + A10 strings are equal | Any equality flags |

The 0.50 line is REV-14 9.3's threshold. T3 extends it to fill-in formulas. The note-name mask is new here: an edit
request (A10) with new notes but the same words is a formula too.

Planted pairs (scratch script; base text as in kit 3.2):

| Case | Pair | T1 | T2 | T3 (T1 / T2) | Flag | Shows |
|---|---|---|---|---|---|---|
| OA-1 | identical | 1.0000 | 1.0000 | 1.0000 / 1.0000 | yes (also T4) | |
| OA-2 | upper case, ";" for "," | 1.0000 | 1.0000 | 1.0000 / 1.0000 | yes (also T4) | normalising works |
| OA-3 | one word changed | 21/31 = 0.6774 | 141/165 = 0.8545 | same | yes | |
| OA-4 | four words changed | 9/43 = 0.2093 | 107/200 = 0.5350 | same | yes (T2) | T2 catches light edits that T1 misses |
| OA-5 | sentences swapped | 22/30 = 0.7333 | 144/160 = 0.9000 | same | yes | |
| OA-6 | unrelated brass-band text | 0.0000 | 0.0000 | same | no | |
| **OA-7** | **masked variant**: "Jig instrumental in G major at 112 BPM, 6/8 time, about 120 seconds long." vs the same with D major, 104, 150 | 1/21 = 0.0476 | 38/88 = 0.4318 | **10/10 = 1.0000 / 68/68 = 1.0000** | **yes (T3 only)** | T1 and T2 both miss it |
| AR-T4 | longer masked variant: a rock-song formula with key, tempo, metre, bars and one bar number changed | 8/38 = 0.2105 | 62/140 = 0.4429 | 22/22 = 1.0000 / 110/110 = 1.0000 | yes (T3 only) | the formula stays caught at 26 words |
| AR-T6 | A10 formula: "In the chorus ... between A2 and A3 ..." vs "In the verse ... between C#3 and D4 ..." | 10/31 = 0.3226 | 77/135 = 0.5704 | 17/23 = 0.7391 / 95/120 = 0.7917 | yes | the note-name mask |
| AR-T1 | same topic, written independently | 0/53 = 0.0000 | 22/284 = 0.0775 | same | no | shared subject is not a flag |
| AR-T2 | same topic, one shared phrase ("warm electric piano chords") | 0/48 = 0.0000 | 37/233 = 0.1588 | same | no | a shared stock phrase is not a flag |
| AR-T3 | eight of 29 words changed | 1/51 = 0.0196 | 66/237 = 0.2785 | same | no | a real rewrite passes |
| AR-T5 | same values (E minor, 120 BPM, 4/4, 32 bars), new words | 0/34 = 0.0000 | 17/148 = 0.1149 | 0/32 = 0.0000 / 21/151 = 0.1391 | no | masking does not flag shared values alone |
| AR-T7 | A10 independent, same RANGE and DENSITY targets | 0/45 = 0.0000 | 17/207 = 0.0821 | 0/45 = 0.0000 / 17/220 = 0.0773 | no | two honest requests for one check pass |

Margin: every independent pair is at or below 0.16 on every measure. Every copy or formula has at least one measure
at or above 0.535. The line at 0.50 sits in that gap. OA-4 (0.5350) is the closest flag, so changing a few more words
than four in 29 may pass T2 (AR-T3, eight words, passes). T1-T3 are not a proof of originality; A15 stays the first
control.

### 2.2 M1 plan text (A9)

Definition:
1. Take the canonical plan (`mgl format` output of the pinned release).
2. Split into tokens on white space and on `{ } ; | ,`.
3. **Rename declared names.** Every name declared right after `SECTION`, `HARMONY`, `THEME` or `TRACK` gets `N1`,
   `N2`, ... in order of first declaration. Every later use of that name becomes its `N` token. A token right after
   `ROLE` or `TYPE` is an enum value and is never renamed, even if a track has the same name (a track called `BASS`
   with `ROLE BASS`).
4. Drop every reserved keyword (the release's `mgl grammar --format json` keyword index; `docs/mgl/grammar.md`
   "Keyword index").
5. Word 5-gram Jaccard on what is left: names as `N` tokens, key, tempo, metre, bar counts, chord symbols, pitches,
   note values, engine names and numbers.

Threshold: **≥ 0.50 flags**, against other briefs and the prompt-kit plans of kit 3.1.

Step 3 is new. Without it, a plan with every name changed escaped (raw 17/137 = 0.1241).

| Case | Pair (vs the kit 1.4 plan) | M1 without renaming | M1 as defined | Flag |
|---|---|---|---|---|
| AR-M1e | identical | 77/77 = 1.0000 | 77/77 = 1.0000 | yes |
| AR-M1a | key, tempo and every chord moved to G minor, all else kept | 57/97 = 0.5876 | 57/97 = 0.5876 | yes |
| AR-M1b | every section, harmony, theme and track name changed, key changed | 17/137 = 0.1241 | 75/79 = 0.9494 | yes |
| AR-M1c | independent plan with the same common layout (INTRO/VERSE/CHORUS/OUTRO; KEYS, BASS, PAD, LEAD, DRUMS with the same programs) | 5/148 = 0.0338 | 20/133 = 0.1504 | no |
| AR-M1d | independent plan, other layout (6/8, three tracks) | 0/117 = 0.0000 | 0/117 = 0.0000 | no |

Margin: the closest independent plan is 0.1504; the weakest copy is 0.5876.

### 2.3 M2 melody (THEME), with the short-run fix

**The gap.** The kit's M2 broke the chain at every rest and needed 6 notes in one run. The kit's own HOOK
(E5 D5 B4, rest, G4 A4 B4) is two 3-note runs, so it had no fingerprint at all. In the script, the old rule shared
0 fingerprints with every copy of HOOK (column "old M2" below).

**The fix: two parts.**
- **Bridge short rests.** A rest, or rests in a row, with a total length of at most **G = 1/2** (a half note, 960
  ticks at 480 PPQ) does not break the chain. The note after it is chained to the last sounding note before it. A
  longer rest breaks the chain. The rest's length is not part of any token, so lengthening or removing a short rest
  does not hide a copy.
- **Add a rhythm-free contour.** M2b ignores note values, so a copy with a new rhythm is still caught.

Definitions. Expand `FROM`, `TRANSFORM` and repeat counts first. Pool all THEMEs of a brief. Within each chain:
- **M2a (melody with rhythm).** Token per note after the first: (interval in semitones from the previous sounding
  note, duration ratio to that note as a reduced fraction). Fingerprint = every window of 6 notes (5 tokens) that is
  not exempt under section 3. Transposition and tempo invariant.
- **M2b (contour).** Token = interval only. Fingerprint = every non-exempt window of 6 notes (5 intervals).

Thresholds and route:

| Measure | Between briefs | Against a public corpus (section 7) |
|---|---|---|
| M2a | **1 shared fingerprint is a hard flag** (section 6) | 1 shared fingerprint goes to custodian review |
| M2b | **1 shared fingerprint is a review flag** | 1 shared fingerprint goes to custodian review |

Why these lines (baseline, 179,700 random pairs):
- M2a: 0 pairs shared a fingerprint (95% upper bound by the rule of three: 3 / 179,700 = 1.7 × 10^-5 per pair). A
  shared M2a fingerprint is very unlikely by chance, so it is a hard flag.
- M2b: 37 pairs (2.06 × 10^-4) shared one. At 200 themes (19,900 pairs) that is about 4 chance flags; at 390 themes
  about 16. That is too many to replace on sight, but few enough to read. So M2b goes to review.
- Rejected alternatives, from the same run:
  - a 4-note contour n-gram with a higher match count. At ≥ 1 shared: 2,162 pairs (1.2 × 10^-2). At ≥ 2: 131
    (7.3 × 10^-4). At ≥ 3: 6 (3.3 × 10^-5), but HOOK has only 2 non-exempt 4-note contours, so ≥ 3 can never catch
    it.
  - Two shared 4-note contours that chain into a 5-note contour: 112 pairs (6.2 × 10^-4), three times the M2b rate,
    for the same recall on HOOK.
- Recall: 1,000 copies of HOOK with a random transposition (±7), random note values and a random rest up to 1/2:
  M2b caught 1,000 of 1,000.

Planted cases against HOOK (E5 D5 B4 R G4 A4 B4; 1/4 1/8 3/8 1/8 1/8 1/4 3/4):

| Case | Variant | Old M2 | M2a | M2b | Result |
|---|---|---|---|---|---|
| AR-M2a | transposed +5, same rhythm | 0 | 1 | 1 | **caught (hard)**: the rest-split hook |
| AR-M2b | transposed, all note values doubled | 0 | 1 | 1 | caught (hard): ratios are tempo-free |
| AR-M2c | rest lengthened from 1/8 to 1/2 | 0 | 1 | 1 | caught (hard): rest at the bound |
| AR-M2d | rest removed | 0 | 1 | 1 | caught (hard) |
| AR-M2e | same pitches, new rhythm | 0 | 0 | 1 | caught (review) |
| AR-M2h | HOOK inside a 9-note theme | 0 | 1 | 1 | caught (hard) |
| AR-M2f | rest lengthened to one bar (over G) | 0 | 0 | 0 | not caught: two phrases now, each too short |
| AR-M2g | one note changed (A4 to C5) | 0 | 0 | 0 | no flag, as the kit's golden requires |
| AR-M2m | independent theme (A4 C5 B4 A4 E4 G4 A4) | 0 | 0 | 0 | no flag |

Generic scale material is not over-flagged:

| Case | Pair | M2a | M2b | Why |
|---|---|---|---|---|
| AR-M2p | scale up with a turn (G4 A4 B4 C5 D5 E5 D5) vs the same shape from C5, same rhythm | 0 | 0 | exempt under E1. Under the kit's one-direction wording it shared 1 and 1 and would have flagged |
| AR-M2o | that scale fragment vs a falling scale split by a rest (E5 D5 C5, R, B4 A4 G4) | 0 | 0 | both exempt (E1) |
| AR-M2n | two themes that open with a scale and then leap (D4..B4 then down; E4..C5 then down) | 0 | 0 | the shared scale part is exempt; the leaps differ |
| AR-M2k | E minor arpeggio down, split by a rest | 0 | 0 | exempt (E3) |
| AR-M2l | repeated notes, then a trill | 0 | 0 | exempt (E2) |
| AR-M2q | C C D E F G | 0 | 0 | exempt (E1; repeats do not count as turns) |

Limits that stay:
- A theme with fewer than 6 notes after bridging has no fingerprint. The tool reports the count of such themes.
  The custodian reads each one under M5's read.
- A copy that changes one interval, or that splits a phrase with a rest longer than 1/2, is not caught by M2. The
  author declaration (A15, checklist 1 and 9) and the custodian's read stay the controls.

### 2.4 M3 harmony

Definition: expand each HARMONY into bar cells (the chords of one bar, in order; repeat counts expanded). Write each
chord as (root interval in semitones from the first chord's root of that HARMONY, quality as written after
`mgl format`). Enharmonic roots are equal. A flag needs a shared contiguous run of **at least 8 bar cells** with the
same tokens in two briefs, after the exemption of section 3 (H1).

Threshold: **≥ 8 cells, hard flag** (a diversity flag: the later brief varies its harmony). There is no corpus check on
harmony (kit 3.3).

| Case | Pair | Flag |
|---|---|---|
| AR-M3a | the kit's 8-chord `lift`, and the same moved to A minor | yes |
| AR-M3b | the same 8 chords with the last one changed | no (run of 7) |
| AR-M3c | I V vi IV twice, in C and in D | no (exempt, H1) |
| AR-M3e | 12-bar blues in A and in C | no (exempt, H1) |
| AR-M3d | the same 4-chord loop in two keys | no (under 8 cells) |

### 2.5 M4 structure signature

Signature: (genre, key, metre, form section types in order, scope kind, the sorted list of checks as (type, track
role, params)). Two briefs match when every part is equal and |tempo difference| ≤ 10 BPM (inclusive). The tempo
test is pairwise, so it is not transitive; each pair is tested on its own.

Threshold: **any match is a hard flag**; the later brief changes at least one part.

| Case | Change from the soul example | Flag |
|---|---|---|
| AR-M4a | tempo 84 to 94 (difference 10) | yes |
| AR-M4b | tempo 84 to 95 (difference 11) | no |
| AR-M4c | key E minor to F minor | no |
| AR-M4d | DENSITY target 6.0..8.0 to 5.0..7.0 | no |

### 2.6 M5 names

Screened fields: A1, A10, every section, harmony, theme and track name.
- **Phrase list (hard).** Any of: "style of", "in the manner of", "sounds like", "sound like", "inspired by",
  "tribute", "homage", "cover of", "remix", "feat", "featuring", "like the song", "soundtrack of", "theme from",
  "from the film", "from the game", "by the band". Matched as whole words on the normalised text.
- **Capital word (review).** A word with a capital first letter that does not start a sentence and is not in the
  allowed list. The allowed list is fixed with this file: note and key names, GM instrument names, the genre labels,
  section and role types, the brief's own declared names, "I", and plain words that are capitalised by custom
  (for example, "Latin", "English").

| Case | Text | Result |
|---|---|---|
| AR-M5a | "A slow late-night groove with warm electric piano chords. Then a quiet ending." | no hit |
| AR-M5b | "A bouncy tune in the style of an old dance band ..." | phrase hit "style of" (hard) |
| AR-M5c | "... feels like Marlo Venn at a late show ..." (an invented name) | capital-word hit "Marlo", "Venn" (review) |
| AR-M5d | "Bright horns open the song. Strings answer in the chorus." | no hit (sentence starts only) |

The custodian also reads every brief once for names the list misses. That read is a review flag.

## 3. Generic material: the exemption test

Generic material is shared vocabulary. It never raises an M2 or M3 flag. The test is mechanical, on whole windows.

**Melody (M2a and M2b), applied to each 6-note window, after rest bridging.** Let p1..p6 be the pitches and s1..s5
the steps (s = p(i+1) - p(i)). The window is exempt if any one holds:
- **E1 stepwise line (scales, scale fragments, melodic cadences).** Every |s| ≤ 2, and among the non-zero steps the
  sign changes at most once. This covers runs up or down, a run with one turn back, repeated notes inside a run,
  and the stepwise cadence figures (3-2-1, 5-4-3-2-1, 7-1).
- **E2 two pitch classes (repeated notes, trills, octave leaps).** The six notes use at most 2 pitch classes.
- **E3 one-way arpeggio.** All non-zero steps have the same sign (at least one is non-zero), and the pitch-class set
  is inside one chord on some root: major, minor, diminished or augmented triad; dominant 7th, major 7th, minor 7th,
  half-diminished 7th or diminished 7th.

A window that mixes two of these (for example, a scale run that ends with a leap) is not exempt. Only the window is
exempt, never the theme: a theme can have exempt and non-exempt windows.

**Harmony (M3).**
- **H1 common loops.** A run is exempt if it is only repeats of one cycle from this closed list, in any rotation and
  any key: I V vi IV; I vi IV V; vi IV I V; I IV V I; ii7 V7 Imaj7 Imaj7; i iv V i; i bVII bVI V; the 12-bar blues
  (I7 I7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 I7).
- **H2 cadences.** V-I, IV-I, ii-V-I, IV-V-I, V-vi, iv-i, V-i and bVII-I are at most 3 cells, so they can never reach
  the 8-cell line alone. A cadence inside a longer shared run does not exempt the run.

**Text.** No exemption beyond the T3 masks. Stock phrases are short, and AR-T2 shows they stay far below 0.50.

The lists in E3 and H1 are closed. Adding to them is a rules change (see the status note).

## 4. Genre list and balance

### 4.1 The 16 labels (closed; a stratum label only, it selects no engine)

| Label | One-line definition |
|---|---|
| `pop` | Song-form music built around a catchy hook and a clear verse-to-chorus lift, steady beat, plain diatonic harmony. |
| `rock` | Band music led by guitars and drums with a strong backbeat, riffs or power chords. |
| `folk` | Acoustic, tune-led music with simple harmony, strummed or picked strings; includes dance tunes in 3/4 or 6/8. |
| `country` | Song-form music with bright guitars, simple major-key harmony and a two-beat or shuffle bass. |
| `blues` | Built on the 12-bar or 8-bar blues form or the blues scale, with dominant-seventh chords, shuffle or straight. |
| `jazz` | Swing or straight-eighth feel with seventh and extended chords, ii-V motion, walking bass or comping. |
| `soul` | Slow to mid-tempo groove with gospel-tinged chords, electric piano or organ, and a warm bass. |
| `funk` | Syncopated sixteenth-note groove of short riffs on one or two chords, with weight on the downbeat. |
| `rnb` | Contemporary rhythm and blues: smooth lead lines over extended chords and a laid-back programmed beat. |
| `hip_hop` | Beat-led loops with a heavy kick and snare, sparse looped harmony, usually 70-100 BPM. |
| `electronic` | Synthesiser music with a steady programmed beat, arpeggios and builds, for dancing or listening. |
| `ambient` | Slow or beatless music of sustained pads and textures, with little or no drum part. |
| `latin` | Latin-American dance rhythms (for example clave-based, bossa or tango feels) with syncopated bass and percussion. |
| `reggae` | Offbeat chord stabs, one-drop or steady kick drums, a bass-led mix, slow to mid tempo. |
| `classical` | Concert-music idioms: functional harmony and voice leading in piano, chamber or orchestral textures, no drum kit. |
| `film` | Descriptive cue music for a scene or mood, orchestral or hybrid, in a free form. |

No label or definition names an artist, a work or a brand. The definition guides the author's A1 and
A9. It is never scored.

### 4.2 Balance rule

- **Per batch of 15** (5 `track`, 5 `section`, 5 `region`; kit 6.1): **at most 2 briefs per genre**. So every batch
  has at least 8 genres. A genre's share of any union of whole batches is then at most 2/15 = 13.3%, under the kit's
  15% cap (kit 6.4), whatever the final size.
- **Per tranche** (a whole number of batches): the same 2-per-15 cap holds by construction. The custodian checks it
  at intake. A brief that would break it goes back to the author for another genre before audit.
- **Within one scope kind of a batch:** at most 1 brief per genre among the 5, so each genre is spread over the
  strata.
- **Replacement** keeps the scope kind. It keeps the genre, or takes a genre still under its cap in that batch.
- **Target, not a rule:** each genre in at least 4% of the sealed set (8 of 195, 6 of 130). The report states any
  genre below it.
- **Seeded prefixes:** the study uses a seeded prefix (kit 6.2), which is not batch-aligned. A prefix can exceed 15%
  in one genre by chance. The custodian reports the largest genre share at the final n and takes no action: the
  order is outcome-blind and is never redrawn.

## 5. Threshold summary (frozen with this file)

| Measure | Compared on | Flag line | Tier | Ties |
|---|---|---|---|---|
| T1 | A1, A10, A1 + A10 | Jaccard ≥ 0.50 (2i ≥ u) | hard | at 0.50 flags; under 5 words: n/a |
| T2 | same | ≥ 0.50 | hard | at 0.50 flags |
| T3 | same, masked | either masked value ≥ 0.50 | hard | at 0.50 flags |
| T4 | A1 + A10 | equal after normalising | hard | |
| M1 | A9 (renamed, keywords dropped) | ≥ 0.50 | hard | at 0.50 flags |
| M2a | THEMEs, rests ≤ 1/2 bridged | ≥ 1 shared non-exempt 6-note fingerprint | hard between briefs; review vs corpus | sets, distinct |
| M2b | same, intervals only | ≥ 1 shared non-exempt 6-note contour | review | sets, distinct |
| M3 | HARMONY bar cells | shared run ≥ 8 cells, not H1 | hard (diversity) | 7 cells does not flag |
| M4 | signature | all parts equal and \|Δ tempo\| ≤ 10 | hard (diversity) | 10 flags, 11 does not |
| M5 | names and phrases | any phrase hit / any capital-word hit / the custodian's read | phrase hard; capital word and read review | |

The flag codes are the measure names plus the field (for example `T3-A10`, `M2a`, `M5-phrase`).

## 6. What the custodian does on a flag

### 6.1 Three dispositions

- **REVISE.** The author changes the flagged part of the same brief. The brief keeps B1 and its scope kind. It gets a
  new `brief_sha256`, and every measure is run again.
- **REPLACE.** The author writes a new brief of the same scope kind (kit 6.1). The old brief is withdrawn and never
  sealed. The new brief gets a new B1 and is audited in full.
- **KEEP with a reason.** The brief stays as it is. This is allowed **only for review flags**: M2b between briefs,
  any corpus match (M2a or M2b), an M5 capital-word hit and an M5 read. It needs one reason code from this closed list:
  - `K1-chance`: a melodic match that neither the custodian nor the author recognises as a known tune, and that is
    not also an M2a match between briefs.
  - `K2-not-a-name`: the capital word is a common word, not a name or title.
  - `K3-generic-missed`: the shared material is generic in the plain sense of section 3, but the closed lists missed
    it. It is logged for the next rules version and does not change this one.

Hard flags (T1-T4, M1, M2a between briefs, M3, M4, the M5 phrase list) allow REVISE or REPLACE only. If the author
recognises the tune, or the custodian does, the brief is replaced, whatever the tier.

### 6.2 What the author is told

The flag code and the measure value, for example "`T3-A1` 0.62" or "`M2b` 1". Never the matching text, plan, melody
or chord chart of another brief, an RC1 source, the holdout prompts or a corpus item, and never which brief or author
matched.

### 6.3 Record (hashes only)

One line per flag, in canonical JSON (sorted keys, UTF-8, LF), in the audit log. It goes into B11 and the tranche
manifest. No text, no notes, no chords.

| Field | Content |
|---|---|
| `flag_id` | serial number within the audit |
| `rules_sha256` | sha256 of this file |
| `tool_version` | the audit tool's version and binary sha256 |
| `code` | flag code (section 5) |
| `value` | the exact value as `i/u` or a count |
| `brief_sha256_before` | the flagged brief |
| `match_class` | `brief`, `pilot`, `rc1_tuning`, `rc1_holdout`, `rc1_paper`, `rc1_experiment`, `prompt_kit` or `corpus:<id>` |
| `match_sha256` | the matched brief's `brief_sha256`, or the sha256 of the source file plus the sha256 of the matched item's canonical form |
| `fingerprint_sha256` | for M2 only: sha256 of the shared fingerprint's canonical token string (one per shared fingerprint) |
| `disposition` | `revise`, `replace` or `keep` |
| `reason` | `K1-chance`, `K2-not-a-name`, `K3-generic-missed`, or empty |
| `brief_sha256_after` | the revised brief, or the replacement's `brief_sha256`; empty for `keep` |
| `date` | ISO date of the disposition |

Research and engineering see the per-tranche report of kit 3.5: counts per code, tier and disposition, KEEP counts
per reason code, and the final maximum per measure and source. They never see the lines above, because a hash of a
withheld brief next to a value can still hint at its content.

## 7. Public corpora (proposal only; nothing downloaded)

Rules:
- Only sources whose licence allows computing and keeping derived hashes are used. A source of transcriptions of
  copyrighted songs is not used, even if the collection itself has an open licence, unless the owner approves it
  after a licence review.
- Getting any source is a manual act the owner approves (D10). No tool downloads anything.
- Only M2a and M2b fingerprints are kept, hashed. No melody is stored. The fingerprint file's sha256 goes in the
  report.
- A corpus match is always a review flag (section 6), because chance matches grow with corpus size.

Candidates. The licence status below is **unverified**: each must be checked against the source's own terms at P05.

| Source | Kind | Why | Licence status to check |
|---|---|---|---|
| Essen Folksong Collection (Humdrum/EsAC encodings) | monophonic folk melodies | large, melody-only, old tunes | research-use terms; derived-hash use to confirm |
| Ryan's Mammoth Collection (1883), in an open encoding | fiddle and dance tunes | public-domain tunes; covers `folk` and dance metres | public domain for the tunes; the encoding's own licence to confirm |
| OpenEWLD (the public-domain subset of the Wikifonia lead sheets) | lead-sheet melodies | song-form melodies with chords | stated as public domain; to confirm per file |
| Mutopia Project scores | engraved classical and folk scores | covers `classical` | public domain or Creative Commons per piece; to confirm |
| Nottingham Music Database (ABC) | folk dance tunes | small, melody-only | to confirm |
| Excluded unless the owner decides otherwise: large MIDI collections of popular songs (for example the Lakh MIDI dataset) | transcriptions | best coverage of pop hooks | open dataset licence does not cover the underlying songs |

For the text measures, the published task lists of prior symbolic-edit benchmarks (named in
[r08-full-reads.md](r08-full-reads.md)) are the candidates, under the same licence check.

If no source is approved by P05, the corpus part does not run, and the protocol states the gap (kit 3.4).

## 8. Tool goldens

The audit tool (kit 3.6, D9) takes these as goldens, with the values above: OA-1..OA-7, AR-T1..AR-T7, AR-M1a..e,
AR-M2a..AR-M2q, AR-M3a..e, AR-M4a..d and AR-M5a..d. The random baseline of section 2.3 is a justification only. It is
not a golden, because its themes come from Python's generator, which a C++ port does not reproduce. If the port gives
a different value on any planted case, the case is checked by hand against the definitions here, and the difference
is explained and recorded before the first audit.
