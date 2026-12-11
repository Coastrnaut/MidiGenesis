# H1 staging: brief grammar (F0a-2) for design v7.1, version 2

**Status: staged, hashed at H1.** The lock-block field "grammar hash" is the lowercase hex sha256 of this file's git
blob at the H1 commit (design §3.1 [v7.0: b183-G1]). Any byte change after RT's grammar check PASS needs a new RT check
before H1. Writer: research (the grammar writer of §3.1). Research writes no brief; neither brief writer edits this
grammar. Written 2026-12-10 (EST), doc-only, outcome-blind. LF line ends, UTF-8.

**Version 2.** Same as `grammar.md` (b198 draft) except: O-1 is closed by the staged F16 table `f16-table.md` (rulings
§136), whose four role lines and required-roles entry are copied byte for byte into F3, F5, §6 and the input log; O-2
to O-4 carry the §136 rulings (§7); the input log and exposure note gain the version-2 inputs. Nothing else changed.
`grammar.md` stays as the version-1 record; this file replaces it for RT's grammar check and for H1.

## 0. Input log

Version-1 inputs were read from git blobs (`git cat-file blob <commit>:<path>`) at research/paper commit
`63619cf774c4ca6fdbbeebdabdb85696f0f8b87d`; version-2 inputs at research/paper commit
`362bd20614e5aa2e7812dcaf8b794899e84119e6`, except `f16-table.md`, which is new and not yet committed: its blob id is
`git hash-object` of the file and its sha256 is over the file's LF bytes, which are the bytes git stores (the file has no
CR). "sha256" is over the blob bytes.

| Input | Path | git blob id | sha256 of blob bytes | Parts used |
|---|---|---|---|---|
| Design v7.1 (pre-lock 66d1fc94) | `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` | `46374fafe68b6c83a46a948d3bb824d74992b3fe` | `4e378387e3a878bd21c35b83691baa3332775a2b2d4b592cc8352683f47b57c6` | §4 (every bullet: form, initial state, F16 table columns, onset rule, SysEx, format, drums channel, originality); §3.1 originality and check rules ("no lyrics, titles or quoted melodies", "artist-imitation check", "grammar validation", "no copied songs, no artist imitation" in §4) and the dev-seed bullet (the seed fixes DW's choices "in dev-brief order") |
| F16 hard-requirement table (values) | `docs/lab/research-review-audit/agents-1210b/h1-staging/f16-table.md` | `cce94a7cd21b8c9934a8214415930068b2838e2f` | `04e2a9dc5e8aa380756e93e4214560ee7eb0ad13042fbc0951ec3a1a8974187f` | §2 block: the four role lines (copied into F3 and §6) and the required-roles line (copied into F5); section rule (checked against the plans of §2) |
| Grammar version 1 (b198) | `docs/lab/research-review-audit/agents-1210b/h1-staging/grammar.md` | `b4e34e6d19d23f576fd87dea68b93553ea4f3785` | `16914887d4ead402998cde000e557ec72d46e3d926c4d682e99a8b800536867f` | whole file (the base of this version) |
| Rulings 2026-12-10 | `docs/lab/research-review-audit/rulings-2026-12-10.md` | `093400f0290794dfa5a3f2a10827b61628ce77b1` | `8e83dc7d9ab4c0f3f71e5d91c1bff67c4cf51b45dbb68efd4e1d8b7883e8bffc` | section "## 136." only (O-1 to O-4 rulings); no other section read |

**Exposure note, version 2 (for RT).** The version-2 writer read: design v7.1 lines 100-120 (end of §3.1, §4) and
186-192 (§9 rows 1-4); `grammar.md`; rulings section 136 only; and, for the F16 values, product source at
`362bd2061` (the files listed in `f16-table.md` §0). A search of the design for role words also showed the §6.1 Q6 and
Q8 row text (design lines 159 and 161, the same rows version 1 saw in b98 part 4). No content from those rows is used.
Not read: tuning prompts, RC1 prompt lists or results, arm outputs, sealed sets, run outputs, cells files, lane logs,
other rulings sections, MidiGenesis-out.

**Exposure note (for RT).** The same writing session also read, for the H1 runbook task: other parts of design v7.1
(§1-§3, §9 rows 1-11, §20-§23b, §25 Timing and Writer isolation rows, §26), `b105/part-1-v7.1-changes.md`,
`b195-h1-registration-v8.md`, `b197-v7.1-readiness.md`, `b178/h1-lock-values-v2.md` and lines 66-74 of
`b136-h1-literals.md`. While searching for a frozen F16 table it saw search-result lines of `b98/part-1-design-v5.md`
(§4) and `b98/part-4-endpoint.md` (the Q3, Q5, Q6 and Q8 rows). No content from any of these is used below. Not read:
tuning prompts, RC1 prompt lists or results, arm outputs, sealed sets, run outputs, cells files, rulings files,
MidiGenesis-out. RT decides whether this exposure is acceptable under the §3.1 input rule or whether a different
research writer must restate this grammar.

## 1. What a brief is

A brief is one plain-text record: the fields of §2 in the order given, each on its own line with the exact label
shown, then one description line (§4). A brief carries no notes (§4: zero notes; no native chords, motifs or notes).
The song's initial state is made from the brief's fields alone (§4).

## 2. Fields

| # | Label | Value | Choice? | Source |
|---|---|---|---|---|
| F1 | `meter:` | `4/4` | fixed | §4 |
| F2 | `length:` | `32 bars` | fixed | §4 |
| F3 | `role <name>:` | four lines, one per row of the F16 hard-requirement table, in table order: `role <name>: track <t>, channel <c>, pitch range <low>-<high>`, copied byte for byte from the table; the drums row has channel 10. The four lines are the F3 block below | fixed (copied) | §4 (table columns; drums channel 10); `f16-table.md` §2 |
| F4 | `plan:` | one of P1-P4 below | **choice "plan"** | §4 (2-3 sections of 8 or 16 bars, 32 bars) |
| F5 | `section <letter>:` | one line per section of the plan: `section <letter>: bars <first>-<last>; required roles: <names>`; letters A, B, C in order; the required roles copied from the F16 table's required-roles entry for that section; that entry is the same for every section, so `<names>` is always `drums, bass, piano, lead` | fixed by F4 and the table | §4 (section boundaries; required roles per section); `f16-table.md` §2 |
| F6 | `tempo:` | `<bpm> BPM`, one value from the tempo list | **choice "tempo"** (metadata) | §4 (brief-derived metadata) |
| F7 | `key:` | `<tonic> <mode>`, tonic from the tonic list, mode from the mode list | **choices "tonic" and "mode"** (metadata) | §4 (brief-derived metadata) |
| F8 | `character:` | one word from the character list | **choice "character"** (metadata) | §4 (brief-derived metadata) |
| F9 | `initial notes:` | `none` | fixed | §4 |

**F3 block** (copied byte for byte from `f16-table.md` §2, sha256
`04e2a9dc5e8aa380756e93e4214560ee7eb0ad13042fbc0951ec3a1a8974187f`; the text between the fence lines, each line ending
with one LF):

```
role drums: track drums, channel 10, pitch range 27-87
role bass: track bass, channel 1, pitch range 28-55
role piano: track piano, channel 2, pitch range 48-84
role lead: track lead, channel 3, pitch range 67-82
```

**F5 required roles** (copied byte for byte from the `f16-table.md` §2 line `required roles in every section: drums,
bass, piano, lead`): `drums, bass, piano, lead`.

**Section plans** (every way to cut 32 bars into 2 or 3 sections of 8 or 16 bars):

| Plan | Sections (bars) | Boundaries after bar |
|---|---|---|
| P1 | A 1-16, B 17-32 | 16 |
| P2 | A 1-8, B 9-16, C 17-32 | 8, 16 |
| P3 | A 1-8, B 9-24, C 25-32 | 8, 24 |
| P4 | A 1-16, B 17-24, C 25-32 | 16, 24 |

Every boundary falls on a multiple of 8 bars, so it is also a boundary of the 16 eight-bar windows and of the four
onset spans (§4).

**Lists** (counted from 0 in the order printed):

- tempo (9): 72, 80, 88, 96, 104, 112, 120, 128, 136
- tonic (12): C, C#, D, Eb, E, F, F#, G, Ab, A, Bb, B
- mode (2): major, minor
- character (12): calm, bright, driving, gentle, steady, playful, dark, warm, airy, tense, hopeful, restless

**Metadata rule.** F6, F7 and F8 are brief-derived metadata, declared as metadata and equal in both arms (§4). They are
not rows of the F16 table and this grammar makes none of them a hard requirement. Whether any later check reads them
is decided by the design (§6), not by this grammar. F6-F8 are research's reversible defaults (RD) for the grammar's
content; RT checks that they add no requirement.

## 3. Choices and the seed

Each brief has five choices: plan (4 options), tempo (9), tonic (12), mode (2), character (12); 10,368 combinations.
Every other field is fixed or copied.

**Dev stream (DW).** The dev seed (32 raw bytes, §3.1) fixes every choice, in dev-brief order k = 1 to 8. For brief k
and choice name c (spelled exactly: `plan`, `tempo`, `tonic`, `mode`, `character`):

1. Form the input bytes: the 32 seed bytes, then the ASCII bytes of `F16-grammar|dev|<k>|<c>` (k in decimal, no
   leading zeros, no spaces, no line end).
2. Take sha256 of those bytes.
3. Read the first 8 bytes of the digest as one unsigned whole number, most significant byte first.
4. index = that number modulo the length of the list for c. For `plan`, index 0 = P1, 1 = P2, 2 = P3, 3 = P4.

The custodian can recompute every choice from the revealed seed. The modulo step favours small indexes by less than
1 in 10^15 for these list lengths; this is disclosed and ignored.

**Test vector (dry run only; never a real seed).** Seed = 32 bytes of value 0, k = 1:

| c | sha256 (hex) | first 8 bytes | index | value |
|---|---|---|---|---|
| plan | `98b137396d4bd2c4b8606998052a18c7d7315375547aba3d9c5fc2d6c93b1050` | `98b137396d4bd2c4` | 0 | P1 |
| tempo | `5e2eec0029e851a3e84dd66dff19fda576515e21baa0a765a9ce8a51b345ea76` | `5e2eec0029e851a3` | 5 | 112 |
| tonic | `31fa691bdc455e8b4461971894a6c82ff23a716464719b0a189d376020dd38ae` | `31fa691bdc455e8b` | 11 | B |
| mode | `ac2522f61d782739ecc340f099e24d796a591cab82f98ad9135b9b15f3de3b09` | `ac2522f61d782739` | 1 | minor |
| character | `3f6692d34a22f19212b36136584ac9fe6b0b72dcf94bb77dec085867dfe63de6` | `3f6692d34a22f192` | 6 | dark |

**Evaluation, pilot and reserve streams.** The design names no seed or random source for the evaluation writer's
choices. This grammar does not invent one (open item O-2).

## 4. Description

After F9, one line `description: <text>`: 1 to 3 sentences, at most 60 words (a word = a run of characters between
spaces), plain English, describing the song's mood and how its sections differ, using only the chosen fields and plain
musical words (for example louder, quieter, sparser, fuller, higher, lower, rising, falling, steady).

- **D1** No quoted text, no lyrics or words to be sung, no song or work title (§3.1: no lyrics, titles).
- **D2** No name of any person, group, song, album, work, genre, era, place, brand or product (§4: no artist imitation).
- **D3** No "in the style of", "like", "sounds like", "inspired by" or similar, applied to any existing music or
  musician (§4: no copied songs, no artist imitation).
- **D4** No melody, chord sequence or rhythm given as notes: no note names, pitch or chord symbols, interval sequences
  or rhythm patterns (§3.1: no quoted melodies). F7's key is the only pitch information in a brief.
- **D5** Nothing that conflicts with F1-F9 or the F16 table: no other meter, length, role, track, channel or range; no
  meter or tempo change; no SysEx; no request for a silent 8-bar span (§4 onset rule).
- **D6 (RD)** No mention of tools, tool use, validation, checks, requests, money, time limits, arms, models, AI or this
  study, so the brief gives neither arm a cue.
- **D7 (RD)** No instruction on how to work (no plan, steps or method); the brief describes the song only.

## 5. Grammar validation (the §3.1 sealing check "grammar validation")

A brief passes iff all of these hold; the copying check and the artist-imitation check of §3.1 run separately.

- **V1** Exactly the labels F1-F9 and `description:` appear, in that order, one per line, each once (F3 four times,
  F5 once per section of the plan).
- **V2** F1 = `4/4`, F2 = `32 bars`, F9 = `none`.
- **V3** The four F3 lines equal the F16 table rows byte for byte, in table order.
- **V4** F4 is one of P1-P4 and the F5 lines give that plan's sections, letters and bars exactly.
- **V5** Each F5 required-roles list equals the F16 table's entry for that section.
- **V6** F6, F7 and F8 values are in their lists.
- **V7** Dev stream only: F4, F6, F7 and F8 equal the values computed from the dev seed by §3 for that brief's k.
- **V8** The description has 1 to 3 sentences and at most 60 words.
- **V9** The description breaks none of D1-D7 (checked by reading).

A failed evaluation-stream brief is replaced from the reserve before sealing and logged (§3.1). The design gives the
dev stream no reserve; this grammar's default (RD, open item O-3): DW rewrites only the description of a failed dev
brief, logged in DW's input log; the seed-fixed fields never change.

## 6. Brief template (not a brief)

```
meter: 4/4
length: 32 bars
role drums: track drums, channel 10, pitch range 27-87
role bass: track bass, channel 1, pitch range 28-55
role piano: track piano, channel 2, pitch range 48-84
role lead: track lead, channel 3, pitch range 67-82
plan: <P1 | P2 | P3 | P4>
section A: bars <first>-<last>; required roles: drums, bass, piano, lead
section B: bars <first>-<last>; required roles: drums, bass, piano, lead
section C: bars <first>-<last>; required roles: drums, bass, piano, lead    (plans P2-P4 only)
tempo: <bpm> BPM
key: <tonic> <mode>
character: <word>
initial notes: none
description: <1 to 3 sentences>
```

## 7. Open items for RT's grammar check

- **O-1 (closed in version 2, rulings §136).** Version 1 found no committed file holding the F16 table's values. Under
  ruling §136, research wrote them as their own staged file, `f16-table.md` (git blob
  `cce94a7cd21b8c9934a8214415930068b2838e2f`, sha256
  `04e2a9dc5e8aa380756e93e4214560ee7eb0ad13042fbc0951ec3a1a8974187f`), from the product's role definitions (cited by
  path and line) and design §4; design text is unchanged. §0 lists it; F3, F5 and §6 copy its four role lines and its
  required-roles entry byte for byte; V3 and V5 check against it. The H1 record carries its sha; EL's byte-diff
  confirms its §2 block appears verbatim in both arms' fixed system text (§9 row 2); RT checks it against §4 and the
  cited source lines before H1. Three of its values are research staging defaults (`f16-table.md` §4: the four roles,
  their track order, all four roles required in every section); RT checks them with the table.
- **O-2 (ruled, rulings §136).** No seed or random source is named in this grammar for the evaluation, pilot and
  reserve streams' choices. RT rules on it from the design text in its grammar check. If the design is silent, those
  briefs use the salt-sealed order of design §3.1, and no new random source is added. This grammar adds none.
- **O-3 (kept, rulings §136).** The dev-brief rewrite default in §5 (RD) stands: a dev brief that fails validation gets
  its description rewritten by DW only; the seed-fixed fields never change.
- **O-4 (noted, rulings §136).** The exposure note in §0: a disclosed glimpse of design-part endpoint text (b98 part 4
  rows in version 1; the same Q6 and Q8 rows of design §6.1 in version 2). It is design text, not results. RT notes it,
  and it has no effect.
