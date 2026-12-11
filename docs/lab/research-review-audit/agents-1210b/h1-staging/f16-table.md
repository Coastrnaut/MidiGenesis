# H1 staging: F16 hard-requirement table (values) for design v7.1

**Status: staged, hashed at H1.** The H1 record carries the lowercase hex sha256 of this file's git blob at the H1
commit (rulings §136). Any byte change after RT's check needs a new RT check before H1. Writer: research, under the
research lead's ruling §136 (owner 22:06 overnight authority; reversible, before H1; no design text changes). Written
2026-12-10 (EST), doc-only, outcome-blind: no results, run outputs, cells files, lane logs or tuning prompts were read.
LF line ends, UTF-8.

This file holds the table's values only. Section 2 is the table itself: the block whose bytes appear verbatim in both
arms' fixed system text (design §4, §9 row 2). Sections 3 and 4 give the source of every value; they are not part of
the block.

## 0. Input log

All inputs were read from git blobs (`git cat-file blob <commit>:<path>`) at research/paper commit
`362bd20614e5aa2e7812dcaf8b794899e84119e6`. "sha256" is over the blob bytes. Line numbers in sections 3 and 4 are at
that commit. Ruling §136 names the candidate source: RT re-reads each cited line at the candidate SHA before H1, and any
difference reopens this file.

| Input | Path | git blob id | sha256 of blob bytes | Parts used |
|---|---|---|---|---|
| Design v7.1 | `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` | `46374fafe68b6c83a46a948d3bb824d74992b3fe` | `4e378387e3a878bd21c35b83691baa3332775a2b2d4b592cc8352683f47b57c6` | §4 (lines 103-119); §9 row 2 (line 190) |
| Grammar draft (b198) | `docs/lab/research-review-audit/agents-1210b/h1-staging/grammar.md` | `b4e34e6d19d23f576fd87dea68b93553ea4f3785` | `16914887d4ead402998cde000e557ec72d46e3d926c4d682e99a8b800536867f` | F3 and F5 line formats, §2 section plans P1-P4, O-1 |
| Rulings 2026-12-10 | `docs/lab/research-review-audit/rulings-2026-12-10.md` | `093400f0290794dfa5a3f2a10827b61628ce77b1` | `8e83dc7d9ab4c0f3f71e5d91c1bff67c4cf51b45dbb68efd4e1d8b7883e8bffc` | section "## 136." only (no other section read) |
| Track roles, percussion channel | `include/midigenesis/core/score.h` | `6810d3d55ada2da03a3989b0ff8448cb236aba8e` | `a2aa86b7a291574a292c248291d7adf5e88306ae76967ba358a8627e76aa164f` | lines 42-44 (TrackRole), 47 (kPercussionChannel) |
| Role names | `src/core/score.cpp` | `0cbd5c82b5d7a411f72974c8a983dfd96d085fc2` | `e0c3a1bd0813fc83ebe208dba4a3f52fcf1bc6ad30c22dc44db5495ac4503d7a` | lines 11-12 (kRoleNames), 15 (roleName) |
| Channel assignment | `src/core/validate.cpp` | `481b85fa9091b388a25b8247d088d63d0769e1ee` | `4ca14da774d6b53472b944a9ccebe17c8cbf935827053a0ab262b1e26b42c09d` | lines 162-174 (assignChannels) |
| Song presets, track name and range rule | `src/generators/song.cpp` | `ec768581d151fea1c38f6870ada19dc3a7c76203` | `4cf3f34f6282509e4a65392db5309a1610109edebaba956d7b6f51661f8ce9d3` | lines 22-70 (built-in preset list), 53-56 (jazz preset), 230-240 (range and name), 245 (role rest rule) |
| Instrument profiles | `src/theory/voice_counterpoint_instruments.cpp` | `502351e1a136e75879a1e29d44d856b5fbe28340` | `5bd397c3b9261288e53c12b0388dd0d7771e09431c15ab96154d822ec7809664` | lines 175, 177, 183, 184, 190, 193 (profiles); 205-209 (role defaults) |
| Register lanes | `src/generators/rhythm_arrangement.cpp` | `8dd0d7e771d153032c13d32cd04fd10618c4ccb1` | `9ca34a50c97ec1446aa8e203f1b073b25e4892fa2c891e66e4e0f5f482699ac1` | lines 443-446 (defaultLanes) |
| Generator fixture ranges (consistency only) | `src/generators/catalog.cpp` | `6a9d6a8521074e522eaadb1a8a44681d3320d0da` | `df06556190372b67acce4716a0ce832dfb46c139b1f457a45aa106fc51cc2c18` | lines 70-76 |
| MGL range gate (consistency only) | `src/mgl/lint.cpp` | `55c4611cac5b993b2401ea774dc1593b3d3efc4d` | `60c2bd15ecb759f44468413edd260cbb46c5e4ffd2ac2ea726020718e5df73fa` | lines 60-66 (gateRange) |

## 1. Conventions

- Channels are written 1 to 16, as design §4 writes "drums channel 10". The product stores them 0 to 15
  (`include/midigenesis/core/score.h:47`: `kPercussionChannel = 9;  // GM channel 10, zero-indexed`), so channel c in
  the table is stored value c - 1.
- A pitch range `<low>-<high>` is in MIDI note numbers and includes both ends.
- Rows are in table order: drums, bass, piano, lead. Grammar F3 copies the four role lines in this order.

## 2. The table (verbatim block)

The block is the text between the two fence lines below, without the fence lines. Each line ends with one LF.

```
F16 hard requirements
role drums: track drums, channel 10, pitch range 27-87
role bass: track bass, channel 1, pitch range 28-55
role piano: track piano, channel 2, pitch range 48-84
role lead: track lead, channel 3, pitch range 67-82
sections: 2 or 3 sections, each of 8 or 16 bars, together 32 bars; every section boundary falls after bar 8, 16 or 24
required roles in every section: drums, bass, piano, lead
onset: each aligned **onset span** j = 1..4 (bars 1-8, 9-16, 17-24, 25-32) has >= 1 note-on (velocity > 0, any role or channel) at a tick t, 32 x PPQ x (j - 1) <= t < 32 x PPQ x j (4/4); notes held from an earlier span do not count.
```

## 3. Source of each value

| Row / column | Value | Source |
|---|---|---|
| number of roles | 4 | design §4 line 104 ("4 roles") |
| role names | drums, bass, piano, lead | **research staging default** (S1), from `src/generators/song.cpp:55-56` (jazz preset roles Drums, Bass, Piano, Lead) spelled as `src/core/score.cpp:11-12` (kRoleNames "drums", "bass", "piano", "lead") |
| track names | drums, bass, piano, lead | `src/generators/song.cpp:239` (`t.name = rs.name.empty() ? roleName(rs.role) : rs.name;`; the jazz preset gives no track name, `song.cpp:55-56`), `src/core/score.cpp:15` |
| drums channel | 10 | design §4 line 119 ("drums channel 10"); `include/midigenesis/core/score.h:47`; `src/core/validate.cpp:168` |
| bass, piano, lead channels | 1, 2, 3 | `src/core/validate.cpp:162-174` (assignChannels: drum roles get stored channel 9; the other tracks take the free channels 0, 1, 2, ... in track order, skipping 9); in table order drums, bass, piano, lead this gives stored 0, 1, 2 = channels 1, 2, 3. Track order is staging default S2 |
| drums range | 27-87 | `src/theory/voice_counterpoint_instruments.cpp:193` (drum_kit 27, 87), the drums role default (`:207`); the jazz preset names no drums instrument (`song.cpp:55`) and `rhythm_arrangement.cpp:444-446` has no drums lane, so `song.cpp:233-236` keeps 27-87; same as `catalog.cpp:71` |
| bass range | 28-55 | `song.cpp:233-236` applied to the jazz bass: electric_bass 28-67 (`voice_counterpoint_instruments.cpp:184`, `song.cpp:55`) narrowed to the Bass lane 28-55 (`rhythm_arrangement.cpp:444`); width 27 >= 12, so the lane applies |
| piano range | 48-84 | `song.cpp:233-236` applied to the jazz piano: acoustic_piano 21-108 (`voice_counterpoint_instruments.cpp:175`, `song.cpp:55`) narrowed to the Piano lane 48-84 (`rhythm_arrangement.cpp:444`); width 36 >= 12 |
| lead range | 67-82 | `song.cpp:233-236` applied to the jazz lead: trumpet 54-82 (`voice_counterpoint_instruments.cpp:190`, `song.cpp:56`) narrowed to the Lead lane 67-91 (`rhythm_arrangement.cpp:444`); width 15 >= 12 |
| section rule | 2 or 3 sections of 8 or 16 bars, 32 bars | design §4 line 104 ("32 bars in 2-3 sections of 8 or 16 bars"). "Boundary after bar 8, 16 or 24" follows from it: the only cuts of 32 bars into 2-3 parts of 8 or 16 bars are the grammar's plans P1-P4 (boundaries 16; 8, 16; 8, 24; 16, 24) |
| required roles per section | all four in every section | **research staging default** (S3) |
| onset row | the definition sentence | design §4 lines 110-112, copied character for character from "each aligned" to "do not count." (the two source line breaks, each a line end plus two spaces of list indent, become one space); `onset: ` is the row label. Design §4 lines 113-116: the rule is a row of this table |

**Consistency checks (not sources).** Each role range lies inside every other range the product defines for that
role at this commit, so a note inside the table range is also inside each of them:

- drums 27-87: drum_kit 27-87 (`voice_counterpoint_instruments.cpp:193`), generator fixture 27-87 (`catalog.cpp:71`).
- bass 28-55: synth_bass and electric_bass 28-67 (`:183`, `:184`), Bass lane 28-55 (`rhythm_arrangement.cpp:444`),
  fixture 28-60 (`catalog.cpp:72`).
- piano 48-84: acoustic_piano 21-108 (`:175`), Piano lane 48-84, fixture 48-84 (`catalog.cpp:73`).
- lead 67-82: synth_lead 36-96 (the Lead role default, `:177`, `:208`), trumpet 54-82 (`:190`), Lead lane 67-91,
  fixture 60-91 (`catalog.cpp:75`). The MGL range gate (`src/mgl/lint.cpp:60-66`) reads the role default or the
  catalogued instrument with that role and program; each of those ranges contains the table range.

## 4. Research staging defaults

The design fixes the number of roles, the drums channel, the section rule and the onset rule, and names the other
columns without values. Where the product defines no value for the F16 form, research chose as follows. Each is
reversible before H1; RT checks each against §4 and the cited lines.

- **S1, the four roles: drums, bass, piano, lead.** Design §4 names only drums. The product has no role list for the
  F16 form. Among the built-in song presets (`src/generators/song.cpp:22-70`), jazz (`:53-56`) is the only one with
  exactly four roles one of which is drums (the other four-role preset, classical, has no drums). It is also the
  product's 32-bar form preset ("32-bar AABA form", `:53`). Taking its roles adds no role the product does not
  already pair together, and its instruments fix every range by the product's own rule (`:233-236`).
- **S2, track order drums, bass, piano, lead.** The jazz preset's role order (`song.cpp:55-56`). With
  assignChannels (`validate.cpp:162-174`) it gives channels 10, 1, 2, 3: each non-drums role on one distinct
  non-percussion channel and drums on channel 10, as the design's role checks require.
- **S3, required roles: all four in every section.** The product defines no required roles per section for this
  form. The jazz preset rests no role in any section: every role has minimum energy 0.0 (`song.cpp:55-56`), and a role
  rests only when the section energy is below that value (`song.cpp:245`). Requiring all four everywhere is the
  strictest choice and the one the product's four-role preset already meets; every section in every plan is at least
  8 bars long. Relaxing it is a design question, not a choice for this file.
- **Lead range 67-82 rather than 67-91.** 67-91 is the result with the Lead role's default instrument (synth_lead
  36-96, `voice_counterpoint_instruments.cpp:177`). The table uses the jazz preset's own lead instrument (trumpet), as
  for the bass and piano rows, which gives the narrower 67-82; it lies inside 67-91 and inside every lead range in
  section 3. Not a separate default: it follows from S1; noted here because RT may prefer 67-91.

## 5. Checks for RT (rulings §136)

1. Each value in section 2 equals its section 3 source at the candidate SHA.
2. The block holds the three column groups of design §4 line 107-108 (role -> track, channel, pitch range; section
   boundaries; required roles per section) and the onset row of lines 110-116, and nothing else.
3. S1-S3 add no requirement beyond design §4 other than the values themselves.
4. At H1, the H1 record carries this file's blob sha256, and EL's byte-diff finds the section 2 block byte-equal in both
   arms' fixed system text (§9 row 2).
