# RT grammar check, staging rehearsal (not the H1 record)

Reviewer: a doc-only reviewer who wrote none of the checked files, acting as a rehearsal of RT's grammar check
(design v7.1 §3.1 [v7.0: b183-G1]). This is not RT's record and does not count toward the §25 b183-G1 check.
Written 2026-12-10 (EST). Outcome-blind: no results, run outputs, cells files, lane logs, tuning prompts, prompt lists or
MidiGenesis-out were read; rulings read only at sections "## 136." and "## 137.".

## 0. What was checked

| Item | Path | git blob id |
|---|---|---|
| F16 table (staged) | `docs/lab/research-review-audit/agents-1210b/h1-staging/f16-table.md` | `cce94a7cd21b8c9934a8214415930068b2838e2f` (sha256 `04e2a9dc...a187f`, matches the grammar's log; LF only) |
| Grammar v2 | `docs/lab/research-review-audit/agents-1210b/h1-staging/grammar-v2.md` | at HEAD `6fa911e33` (LF only) |
| Design v7.1 | `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` | §3.1 (lines 58-101), §4 (102-119), §9 row 2 (190), §25 row b183-G1 (line 967) |
| Source | the 8 files of `f16-table.md` §0 | every blob id at `362bd2061` equals the blob id at HEAD `6fa911e33`, and every sha256 in `f16-table.md` §0 was recomputed and matches |

**Verdict: FAIL** (rehearsal). The values are copied correctly from what they cite, the onset row is exact and the
dev-seed mechanism is sound and reproducible. The failure comes from four corrections: the lead range comes from a
different source than the other rows (C1), the section row is not §4's wording (C2), "required" is never defined (C3),
and the input log does not meet the §25 "only these inputs" test (C4). C5-C8 are small fixes. After C1-C8, a real RT
check is still owed, because the hashes change.

## 1. Check 1: every table value against its cited line

All cited lines were re-read at `362bd2061` (the same blobs as HEAD).

| Value | Cited line | Result |
|---|---|---|
| role names drums, bass, piano, lead | `score.cpp:11-12` kRoleNames entries 0-3; `score.h:42-44` TrackRole Drums, Bass, Piano, Lead first | equal |
| track names = role names | `song.cpp:239` (`t.name = rs.name.empty() ? roleName(rs.role) : rs.name;`); the jazz entry gives no name (`:55-56`) | equal |
| drums channel 10 | `score.h:47` `kPercussionChannel = 9;  // GM channel 10, zero-indexed`; `validate.cpp:168` | equal |
| bass, piano, lead channels 1, 2, 3 | `validate.cpp:162-174`: free list 0..15 without 9, taken in track order, drums skipped | equal (stored 0, 1, 2) |
| drums 27-87 | `voice_counterpoint_instruments.cpp:193` drum_kit 27, 87; `:207` drums default drum_kit; `rhythm_arrangement.cpp:444-446` has no Drums lane | equal |
| bass 28-55 | `:184` electric_bass 28-67, Bass lane 28-55 (`:444`), `song.cpp:236` narrowing (55-28 = 27 >= 12) | equal |
| piano 48-84 | `:175` acoustic_piano 21-108, Piano lane 48-84, 36 >= 12 | equal |
| lead 67-82 | `:190` trumpet 54-82, Lead lane 67-91, max(54,67)=67, min(82,91)=82, 15 >= 12 | arithmetic equal; source choice wrong, see C1 |
| consistency lines | `catalog.cpp:71-75`, `lint.cpp:60-66` | equal |

Fields of InstrumentProfile are name, role, program, low, high (`include/midigenesis/theory/theory.h:145-152`), so the
4th and 5th numbers are the range, as the table reads them.

Line-number slip (C7): the built-in preset list is `song.cpp:22-71` (entries; the initializer is 21-72), not 22-70.

## 2. Check 2: section and onset rows against §4

- **Onset row: exact.** Lines 110-112 joined (line end plus list indent made one space), from "each aligned" to
  "do not count.", equal the table's `onset:` row after the label, character for character (machine compared).
  The `**onset span**` bold marks are part of §4's text and so stay in the block; harmless, noted only.
- **Section row: not word for word.** §4 line 104 says "32 bars in 2-3 sections of 8 or 16 bars". The table says
  "2 or 3 sections, each of 8 or 16 bars, together 32 bars; every section boundary falls after bar 8, 16 or 24". The
  meaning is the same, and the boundary clause follows exactly from the rule (the only cuts are P1-P4: boundaries 16;
  8, 16; 8, 24; 16, 24, checked), but the words are not §4's. See C2.

## 3. Check 3: which range source is principled for a role table

The table is a **role** table: it names role, track, channel and range, and no instrument or program. Its channels come
from a role-generic product rule (assignChannels in track order). Its ranges, though, come from one preset's
instruments (jazz: electric_bass, acoustic_piano, trumpet). Two sources for one table is not consistent, and the
instrument that drives the lead range is not visible anywhere in the table.

The principled source is the product's own path for a role with no named instrument: `song.cpp:233-236` with an empty
instrument, which takes `defaultInstrumentFor(role)` (`voice_counterpoint_instruments.cpp:205-210`) and narrows it to the
role's register lane (`rhythm_arrangement.cpp:443-446`) when at least 12 semitones remain. Three further facts support it:

- trumpet is catalogued as `TrackRole::Brass`, program 56 (`:190`), not as a lead instrument;
- the product's hard range gate for a Lead track (`lint.cpp:60-66`, through `instrumentForTrack`, `:217-221`) finds no
  Lead instrument with program 56 and so falls back to the Lead role default, synth_lead 36-96. To the product, a
  "lead" role's range is a synth_lead range, not a trumpet range;
- the rule needs no preset, so S1 (the role set) no longer carries the ranges with it.

**Rule (one, all four roles): role default instrument, narrowed to the role's default register lane by `song.cpp:236`.**

| Role | Role default (`:207-208`) | Lane (`rhythm_arrangement.cpp:444`) | Result |
|---|---|---|---|
| drums | drum_kit 27-87 (`:193`) | none | **27-87** (unchanged) |
| bass | synth_bass 28-67 (`:183`) | 28-55, width 27 | **28-55** (unchanged) |
| piano | acoustic_piano 21-108 (`:175`) | 48-84, width 36 | **48-84** (unchanged) |
| lead | synth_lead 36-96 (`:177`) | 67-91, width 24 | **67-91** (changes from 67-82) |

Each result lies inside every product range for that role (drum_kit 27-87, fixture 27-87; Bass instruments 28-67,
fixture 28-60; Piano instruments 21-108 and 28-103, fixture 48-84; Lead instruments synth_lead and square_lead 36-96,
fixture 60-91), so the consistency claim still holds once trumpet is dropped from it. The un-narrowed role defaults
(27-87, 28-67, 21-108, 36-96) were considered and rejected: the lane is the product's own role register, and a 21-108
piano "range" would screen nothing.

## 4. Check 4: staging defaults S1-S3

- **S1 (drums, bass, piano, lead): sound; reason should change.** These are the first four entries of the product's role
  list (`score.h:43`, `score.cpp:11-12`), which gives a reason that does not depend on any preset. The jazz preset
  (the only four-role preset with drums, and the product's 32-bar form) then becomes supporting evidence, not the
  source. Values unchanged.
- **S2 (track order drums, bass, piano, lead): sound.** It is the same order as the role list (and the jazz preset), and
  with assignChannels it gives channels 10, 1, 2, 3. Values unchanged.
- **S3 (all four required in every section): sound, and consistent with §4.** §4 names a column "required roles per
  section". The table is fixed and byte-equal in both arms (§9 row 2), while the plan (P1-P4) differs from brief to
  brief. So a per-section entry has to be the same whatever the plan, and one entry that applies to every section is
  the natural form. It adds no requirement beyond the column's own value. Two fixes are needed:
  - The reason cites `song.cpp:245` (energy rest) only. It leaves out `:246`, where an arrangement template can also
    drop a role from a section (C8). Either cite both lines or drop the product-behaviour argument and keep "strictest
    choice, equal in both arms".
  - The table never says what "required" means (C3).

## 5. Check 5: grammar-v2 inputs, O-1 to O-4

- **Inputs (fails as written, C4).** The §25 b183-G1 check (design line 967) needs the grammar input log to "list only
  the F16 table, the originality rules and §4 (0 unlisted inputs)" and to name research as writer. The §0 log of
  grammar-v2 lists four rows: the design (§4, the §3.1 originality and check rules, **and the §3.1 dev-seed bullet**),
  f16-table.md, **grammar.md (v1)** and **rulings §136**. Read literally, CU would count three inputs outside the
  allowed list. Each of them is defensible:
  - v1 is the same writer's earlier draft, made from the same allowed inputs;
  - §136 is a process ruling, with no musical content;
  - the dev-seed bullet (b183-G3) is a design rule the grammar must follow, because it requires the seed to fix DW's
    choices.

  The defence has to be on record before H1, though. The exposure notes also disclose reads that were not used (design
  §9 rows 1-4, §6.1 Q6/Q8 text, the v1 session's wider reads). Those are disclosures, not inputs, and they are
  acceptable as O-4 rules. Also, "Writer: research" appears in the header but not in §0.
- **O-1: closed in form.** It is properly closed by the staged table and its sha, and F3, the §6 template and the F5 roles are
  byte-equal to the table (machine compared). But C1-C3 change the table, so O-1 reopens until the new sha is copied in.
- **O-2: ruled here from the design text.** §3.1 names no random source for the evaluation, pilot or reserve writer's
  choices. Those choices are the evaluation writer's own, within the grammar's lists, under its neutral instructions.
  The salted sealed order (§3 [v6: M11], §3.1 "Sealing") decides the order of the pool and the core and extension
  blocks. It does not pick field values. No new random source is added. The grammar's O-2 wording ("those briefs use
  the salt-sealed order") should say this split exactly (C6).
- **O-3:** kept as ruled in §136; §5 matches.
- **O-4:** noted as ruled in §136; no effect.

## 6. Check 6: dev-seed mechanism and test vector

The mechanism is deterministic and uses the 32 raw seed bytes directly. The input is those 32 bytes followed by the ASCII
of `F16-grammar|dev|<k>|<c>`, then sha256. The first 8 bytes are read as an unsigned number, most significant byte
first, and the index is that number modulo the list length. Nothing in the mechanism hashes the seed as hex text, which
fits b194-N2. Each (k, c) pair is a separate domain, so two choices never share an input.

**Test vector reproduced.** Recomputed with `sha256sum` over 32 zero bytes plus the label, and modulo done by hand
(high and low 32-bit halves):

| c | digest | first 8 bytes | index | value |
|---|---|---|---|---|
| plan | `98b13739...c93b1050` | `98b137396d4bd2c4` | 0 | P1 |
| tempo | `5e2eec00...b345ea76` | `5e2eec0029e851a3` | 5 | 112 |
| tonic | `31fa691b...20dd38ae` | `31fa691bdc455e8b` | 11 | B |
| mode | `ac2522f6...f3de3b09` | `ac2522f61d782739` | 1 | minor |
| character | `3f6692d3...dfe63de6` | `3f6692d34a22f192` | 6 | dark |

All five digests, indexes and values equal the grammar's table. The bias claim (under 1 in 10^15) is true: the bias is
about 12 / 2^64, or about 7 x 10^-19.

## 7. Corrections (exact)

- **C1 (major) Lead range.** In `f16-table.md` §2, change `role lead: track lead, channel 3, pitch range 67-82` to
  `role lead: track lead, channel 3, pitch range 67-91`. In §3, cite every range by the one rule of section 3 above (role
  default `:205-210` plus lane `:443-446` through `song.cpp:233-236` with an empty instrument). Remove trumpet from the
  lead consistency bullet and replace the "Lead range 67-82 rather than 67-91" note with the rule. Copy the new line
  into grammar-v2's F3 block and §6 template.
- **C2 (major) Section row wording.** Use §4's words, with the boundary clause marked as derived. For example:
  `sections: 32 bars in 2-3 sections of 8 or 16 bars; section boundaries after bar 8, 16 or 24 only`. In §3, cite
  line 104 for the first clause and the P1-P4 derivation for the second.
- **C3 (major) Define "required".** The harness reports table violations identically in both arms (§4 line 115), so the
  row must be checkable, just as the onset row was "made exact". Proposed row:
  `required roles in every section: drums, bass, piano, lead (a role is present in a section when its track has >= 1 note-on, velocity > 0, at a tick inside that section's bars)`.
  If research decides the check belongs outside the block, record where it is defined, and note that the arms then see
  an undefined word.
- **C4 (major) Input log.** Either (a) record a ruling before H1 that, for the b183-G1 check, the writer's own earlier
  version, rulings §136 (process only) and the §3.1 dev-seed bullet (b183-G3) count as allowed inputs, and cite that
  ruling in §0. Or (b) split §0 into "content inputs" (exactly: F16 table, originality rules, §4) and "process records"
  (v1 base, §136, the §3.1 dev-seed bullet), and have the same ruling accept the split. In both cases, add
  "Writer: research" to §0.
- **C5 (minor)** In grammar-v2 §0, "f16-table.md, which is new and not yet committed" is now stale (committed at
  `6fa911e33`). After C1-C3, re-log the new blob id and sha256 at the commit that holds them, in §0, the F3 block
  heading and O-1.
- **C6 (minor)** O-2 text: state that the evaluation writer chooses field values within the lists and that the salted
  sealed order decides order only (section 5 above).
- **C7 (minor)** `f16-table.md` §0 and S1: preset list lines `song.cpp:22-71`, not 22-70.
- **C8 (minor)** S1 and S3 reasons as in section 4: the role-list reason for S1; `song.cpp:245-246` (or no
  product-behaviour argument) for S3.

After C1-C8, the table's and grammar's hashes change: RT must check both again before H1 (rulings §136; grammar header).
