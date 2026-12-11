# H1 staging: F16 hard-requirement table (values) for design v7.1, version 2

**Status: staged, hashed at H1.** The H1 record carries the lowercase hex sha256 of this file's git blob at the H1
commit (rulings §136). Any byte change after RT's check needs a new RT check before H1. Writer: research, under rulings
§136 and §138 (owner 22:06 overnight authority; reversible, before H1; no design text changes). Written 2026-12-10
(EST), doc-only, outcome-blind: no results, run outputs, cells files, lane logs, prompt lists or tuning prompts were
read. LF line ends, UTF-8.

**Version 2.** Same as `f16-table.md` (version 1) except for the rehearsal corrections accepted in rulings §138:
C1 (all four ranges by one rule; the lead row becomes 67-91), C2 (the section row in design §4's words, the boundary
clause marked "derived"), C3 (the required-roles row defines "present"), C7 (preset list lines) and C8 (reasons for S1
and S3). `f16-table.md` stays as the version-1 record; this file replaces it for RT's check and for H1.

This file holds the table's values only. Section 2 is the table itself: the block whose bytes appear verbatim in both
arms' fixed system text (design §4, §9 row 2). Sections 3 and 4 give the source of every value; they are not part of
the block.

## 0. Input log

Writer: research.

All inputs were read from git blobs (`git cat-file blob <commit>:<path>`) at research/paper commit
`879ba14de2a07001163a84dd6899b45280a0bbd8`. "sha256" is over the blob bytes. Line numbers in sections 3 and 4 are at
that commit, and each cited line was re-read there for this version. Ruling §136 names the candidate source: RT re-reads
each cited line at the candidate SHA before H1, and any difference reopens this file.

| Input | Path | git blob id | sha256 of blob bytes | Parts used |
|---|---|---|---|---|
| Design v7.1 | `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` | `46374fafe68b6c83a46a948d3bb824d74992b3fe` | `4e378387e3a878bd21c35b83691baa3332775a2b2d4b592cc8352683f47b57c6` | §4 (lines 103-119); §9 row 2 (line 190) |
| F16 table version 1 | `docs/lab/research-review-audit/agents-1210b/h1-staging/f16-table.md` | `cce94a7cd21b8c9934a8214415930068b2838e2f` | `04e2a9dc5e8aa380756e93e4214560ee7eb0ad13042fbc0951ec3a1a8974187f` | whole file (the base of this version) |
| Grammar rehearsal (b202) | `docs/lab/research-review-audit/agents-1210b/h1-staging/rt-rehearsal-grammar.md` | `cdda3a92ccf0328ca3ca088ab4dd22dc059d9a7d` | `ea19334eaef00324c69ea6a7ede4d3815c4915040249be3356114c3a01048e49` | corrections C1-C8 (as accepted in §138) |
| Rulings 2026-12-10 | `docs/lab/research-review-audit/rulings-2026-12-10.md` | `cdef5b5fb62cf9c5b330456cec1e9b81de88c945` | `7d657371150ce051395f5c6740aea53f828c85293956efb6da6d641d7f137b28` | sections "## 136." to "## 138." only (no other section read) |
| Track roles, percussion channel | `include/midigenesis/core/score.h` | `6810d3d55ada2da03a3989b0ff8448cb236aba8e` | `a2aa86b7a291574a292c248291d7adf5e88306ae76967ba358a8627e76aa164f` | lines 42-44 (TrackRole), 47 (kPercussionChannel) |
| Role names | `src/core/score.cpp` | `0cbd5c82b5d7a411f72974c8a983dfd96d085fc2` | `e0c3a1bd0813fc83ebe208dba4a3f52fcf1bc6ad30c22dc44db5495ac4503d7a` | lines 11-12 (kRoleNames), 15 (roleName) |
| Channel assignment | `src/core/validate.cpp` | `481b85fa9091b388a25b8247d088d63d0769e1ee` | `4ca14da774d6b53472b944a9ccebe17c8cbf935827053a0ab262b1e26b42c09d` | lines 162-174 (assignChannels) |
| Track name and range rule; presets (support only) | `src/generators/song.cpp` | `ec768581d151fea1c38f6870ada19dc3a7c76203` | `4cf3f34f6282509e4a65392db5309a1610109edebaba956d7b6f51661f8ce9d3` | lines 230-239 (lanes, instrument, range, name), 245-246 (role rest rules); 22-71 (built-in preset entries) and 53-56 (jazz) as support only |
| Instrument profiles, role defaults | `src/theory/voice_counterpoint_instruments.cpp` | `502351e1a136e75879a1e29d44d856b5fbe28340` | `5bd397c3b9261288e53c12b0388dd0d7771e09431c15ab96154d822ec7809664` | lines 175-178, 183-184, 193 (profiles); 205-210 (defaultInstrumentFor); 217 (instrumentForTrack) |
| Profile field order | `include/midigenesis/theory/theory.h` | `b038bfee79a20eb14f69d7c8d703331aae49a5ac` | `ff8ad5085ed1401756c899069bfd6c7ce06e13b66403a61d8ac95b6139d90067` | lines 145-152 (InstrumentProfile: name, role, program, low, high, ...) |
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
role lead: track lead, channel 3, pitch range 67-91
sections: 32 bars in 2-3 sections of 8 or 16 bars; derived: section boundaries only after bar 8, 16 or 24
required roles in every section: drums, bass, piano, lead (a role is present in a section when its track has >= 1 note-on, velocity > 0, at a tick inside that section's bars)
onset: each aligned **onset span** j = 1..4 (bars 1-8, 9-16, 17-24, 25-32) has >= 1 note-on (velocity > 0, any role or channel) at a tick t, 32 x PPQ x (j - 1) <= t < 32 x PPQ x j (4/4); notes held from an earlier span do not count.
```

## 3. Source of each value

**Range rule (one rule for all four roles, rulings §138 C1).** A role's range is the product's own range for that role
when no instrument is named: `src/generators/song.cpp:233` takes `defaultInstrumentFor(role)`
(`voice_counterpoint_instruments.cpp:205-210`) when the instrument is empty, and `song.cpp:236` narrows it to the role's
register lane (`rhythm_arrangement.cpp:443-446`) when the narrowed range is still at least 12 semitones wide; a role
with no lane keeps the default instrument's range. The 4th and 5th fields of a profile are low and high
(`theory.h:145-152`).

| Row / column | Value | Source |
|---|---|---|
| number of roles | 4 | design §4 line 104 ("4 roles") |
| role names | drums, bass, piano, lead | **research staging default** (S1): the first four entries of the product's role list, `include/midigenesis/core/score.h:42-44` (TrackRole Drums, Bass, Piano, Lead) spelled as `src/core/score.cpp:11-12` (kRoleNames "drums", "bass", "piano", "lead") |
| track names | drums, bass, piano, lead | `src/generators/song.cpp:239` (`t.name = rs.name.empty() ? roleName(rs.role) : rs.name;`): with no track name given, the track is named by its role; `src/core/score.cpp:15` |
| drums channel | 10 | design §4 line 119 ("drums channel 10"); `include/midigenesis/core/score.h:47`; `src/core/validate.cpp:168` |
| bass, piano, lead channels | 1, 2, 3 | `src/core/validate.cpp:162-174` (assignChannels: drum roles get stored channel 9; the other tracks take the free channels 0, 1, 2, ... in track order, skipping 9); in table order drums, bass, piano, lead this gives stored 0, 1, 2 = channels 1, 2, 3. Track order is staging default S2 |
| drums range | 27-87 | range rule: drums default drum_kit 27-87 (`voice_counterpoint_instruments.cpp:207`, `:193`); `rhythm_arrangement.cpp:444-446` has no Drums lane, so 27-87 is kept |
| bass range | 28-55 | range rule: bass default synth_bass 28-67 (`:207`, `:183`) narrowed to the Bass lane 28-55 (`rhythm_arrangement.cpp:444`); 55 - 28 = 27 >= 12 |
| piano range | 48-84 | range rule: piano default acoustic_piano 21-108 (`:207`, `:175`) narrowed to the Piano lane 48-84 (`rhythm_arrangement.cpp:444`); 84 - 48 = 36 >= 12 |
| lead range | 67-91 | range rule: lead default synth_lead 36-96 (`:208`, `:177`) narrowed to the Lead lane 67-91 (`rhythm_arrangement.cpp:444`); 91 - 67 = 24 >= 12 |
| section rule, first clause | 32 bars in 2-3 sections of 8 or 16 bars | design §4 line 104, word for word ("32 bars in 2-3 sections of 8 or 16 bars") |
| section rule, boundary clause (derived) | boundaries only after bar 8, 16 or 24 | derived from the first clause: the only cuts of 32 bars into 2 or 3 parts of 8 or 16 bars are the grammar's plans P1-P4 (boundaries 16; 8, 16; 8, 24; 16, 24), so every boundary falls after bar 8, 16 or 24. Marked "derived" in the block (rulings §138 C2); it adds no requirement beyond the first clause |
| required roles per section | all four in every section | **research staging default** (S3) |
| meaning of "present" | >= 1 note-on (velocity > 0) on the role's track at a tick inside the section's bars | rulings §138 C3, so the row is checkable by the harness in both arms identically (design §4 line 115, "the harness validation reports a violation as issue text in both arms, identically") |
| onset row | the definition sentence | design §4 lines 110-112, copied character for character from "each aligned" to "do not count." (the two source line breaks, each a line end plus two spaces of list indent, become one space); `onset: ` is the row label. Design §4 lines 113-116: the rule is a row of this table |

**Consistency checks (not sources).** Each role range lies inside every other range the product defines for that
role at this commit, so a note inside the table range is also inside each of them:

- drums 27-87: drum_kit 27-87 (`voice_counterpoint_instruments.cpp:193`), generator fixture 27-87 (`catalog.cpp:71`).
- bass 28-55: synth_bass and electric_bass 28-67 (`:183`, `:184`), Bass lane 28-55 (`rhythm_arrangement.cpp:444`),
  fixture 28-60 (`catalog.cpp:72`).
- piano 48-84: acoustic_piano 21-108 (`:175`), electric_piano 28-103 (`:176`), Piano lane 48-84, fixture 48-84
  (`catalog.cpp:73`).
- lead 67-91: synth_lead and square_lead 36-96 (`:177`, `:178`), Lead lane 67-91, fixture 60-91 (`catalog.cpp:75`).
  The MGL range gate (`src/mgl/lint.cpp:60-66`) reads, through `instrumentForTrack` (`voice_counterpoint_instruments.cpp:217`),
  the catalogued instrument with that role and program, or the role default; for each role every such range contains
  the table range.

## 4. Research staging defaults

The design fixes the number of roles, the drums channel, the section rule and the onset rule, and names the other
columns without values. Where the product defines no value for the F16 form, research chose as follows. Each is
reversible before H1; RT checks each against §4 and the cited lines.

- **S1, the four roles: drums, bass, piano, lead.** Design §4 names only drums. They are the first four roles of the
  product's role list (`include/midigenesis/core/score.h:42-44`, `src/core/score.cpp:11-12`), so the choice depends on
  no preset (rulings §138 S1). Supporting evidence only: among the built-in song presets (`src/generators/song.cpp:22-71`),
  jazz (`:53-56`, "32-bar AABA form") is the only one with exactly these four roles. The ranges no longer depend on any
  preset (section 3, range rule).
- **S2, track order drums, bass, piano, lead.** The order of the product's role list (`score.h:42-44`). With
  assignChannels (`validate.cpp:162-174`) it gives channels 10, 1, 2, 3: each non-drums role on one distinct
  non-percussion channel and drums on channel 10, as the design's role checks require.
- **S3, required roles: all four in every section.** The product defines no required roles per section for this form;
  in the product a role can rest in a section through the section's energy (`song.cpp:245`) or an arrangement template
  (`song.cpp:246`), and the table takes neither. The table is fixed and byte-equal in both arms (§9 row 2) while the plan
  differs from brief to brief, so one entry that applies to every section is the natural form. Requiring all four
  everywhere is the strictest choice and is equal in both arms; every section in every plan is at least 8 bars long.
  "Present" is defined in the row itself (rulings §138 C3). Relaxing it is a design question, not a choice for this
  file.

## 5. Checks for RT (rulings §136, §138)

1. Each value in section 2 equals its section 3 source at the candidate SHA, and all four ranges follow the one range
   rule.
2. The block holds the three column groups of design §4 lines 107-108 (role -> track, channel, pitch range; section
   boundaries; required roles per section) and the onset row of lines 110-116, and nothing else; the section row's
   first clause is §4's wording and its boundary clause is marked "derived".
3. S1-S3 and the "present" definition add no requirement beyond design §4 other than the values themselves.
4. At H1, the H1 record carries this file's blob sha256, and EL's byte-diff finds the section 2 block byte-equal in both
   arms' fixed system text (§9 row 2).
