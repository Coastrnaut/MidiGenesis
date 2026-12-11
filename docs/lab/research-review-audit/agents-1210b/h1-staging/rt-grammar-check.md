# RT grammar check record

- Check: design v7.1 §25 row b183-G1, RT's grammar check before H1 (rulings §136, §138).
- Session role: RT, non-writer. This session wrote no part of the grammar, the F16 table or the grammar rehearsal.
- Date and time (system clock, EST): 2026-12-10 22:58 EST.
- Read from git blobs at research/paper HEAD (`5aa46bd5da9eb50e1956dc54d19659bfcdb938be` at the time of the check).
- Outcome-blind: read only the two subject files, design v7.1 lines 58-120, 190 and the §25 b183-G1 row, rulings
  sections "## 136." to "## 139.", and the cited source lines. No results, run outputs, cells files, lane logs, prompt
  lists or holdout paths were opened.

## Subject hashes (recomputed over the git blob bytes, LF, no CR)

| File | git blob id | sha256 | Expected | Match |
|---|---|---|---|---|
| `h1-staging/f16-table-v2.md` | `2ea9a5bc82a1a1e1a21ada596f401d9ded508bac` | `749355c4c15761bdc2ef7699451767ada394848c43f6948e1cbcad5fc0b05a35` | `749355c4...0b05a35` | yes |
| `h1-staging/grammar-v3.md` | (as committed) | `6ae567c4efb322a88501e477e8ad2abf241af090e38b4fba807fdd59ad0feafb` | `6ae567c4...d0feafb` | yes |

The table's blob id and sha256 also equal the values the grammar logs in §0 and O-1.

## Verdict: PASS

Items 1 to 6 all pass. One minor wording note follows; it changes no allowed value and does not block H1.

## Evidence per item

1. **Table values equal their cited source lines; one range rule for all four roles. PASS.**
   All nine cited source files have the same blob id at `879ba14de` (the table's input commit) and at HEAD, and each
   cited line number was re-read and matches. Roles: `score.h:42-44` (Drums, Bass, Piano, Lead first) and
   `score.cpp:11-12` ("drums", "bass", "piano", "lead"). Track names: `song.cpp:239` names an unnamed track by its role.
   Channels: `score.h:47` (`kPercussionChannel = 9`, channel 10) and `validate.cpp:162-174` (drums to 9, others take
   0, 1, 2 in track order), giving 10, 1, 2, 3. Ranges by the one rule of `song.cpp:233-236` (default instrument,
   narrowed to the role's lane if still at least 12 wide; fields 4 and 5 are low and high, `theory.h:145-152`):
   drums drum_kit 27-87 (`instruments.cpp:193`, `:207`), no Drums lane (`rhythm_arrangement.cpp:444-446`), 27-87;
   bass synth_bass 28-67 (`:183`) with lane 28-55, 28-55; piano acoustic_piano 21-108 (`:175`) with lane 48-84, 48-84;
   lead synth_lead 36-96 (`:177`, `:208`) with lane 67-91, 67-91. All four table ranges match. Consistency lines
   (`catalog.cpp:71-75`, `lint.cpp:60-66`) read as stated and are not used as sources.
2. **Section row, onset row and "present". PASS.** The section row's first clause "32 bars in 2-3 sections of 8 or 16
   bars" is word for word in design line 104; the boundary clause is marked "derived:". Enumerating every cut of 32
   bars into 2 or 3 parts of 8 or 16 gives exactly boundaries {16}, {8,16}, {8,24}, {16,24} (the grammar's P1-P4), so
   the derived clause adds nothing. The onset row equals "onset: " plus design lines 110-112 from "each aligned" to
   "do not count." with the two line breaks (LF plus two spaces) joined as one space: checked by byte comparison.
   "Present" is defined in the required-roles row (at least 1 note-on, velocity > 0, on the role's track, at a tick
   inside the section's bars), as ruled in §138 C3. The block holds exactly the §4 column groups and the onset row.
3. **Content inputs list; process records; writer. PASS.** "Content inputs" lists exactly three rows: the F16 table
   v2 (blob and sha256 above), the originality rules (design §3.1 lines 93-94 and §4 line 119, both re-read and
   quoted correctly) and design §4 (lines 103-119). No other content input. Process records are grammar v1, grammar
   v2, rulings §136-§138 and the §3.1 dev-seed procedure; their logged blob ids and sha256 values were recomputed at
   `879ba14de` and match. None of them supplies an allowed value: the fields' allowed values come from the table, §4
   and the grammar's own metadata lists, and the dev-seed procedure only selects among listed values. §0 says
   "Writer: research."
4. **Role lines byte-equal. PASS.** The grammar's F3 block and the four role lines of the §6 template each equal the
   table's four role lines byte for byte (byte comparison).
5. **Only allowed values; deterministic dev seed. PASS.** F1, F2, F9 are §4's fixed values; F3 and F5 are copied from
   the table; F4 is limited to P1-P4, which are exactly the §4 section cuts; F6-F8 are declared brief-derived metadata
   (§4 bullet 2), not hard requirements; D1-D7 only restrict. The seed procedure is fully specified (input bytes,
   sha256, first 8 bytes big-endian, modulo list length). Recomputed for seed = 32 zero bytes, k = 1: plan
   `98b137396d4bd2c4...` index 0 = P1; tempo `5e2eec0029e851a3...` index 5 = 112; tonic `31fa691bdc455e8b...`
   index 11 = B; mode `ac2522f61d782739...` index 1 = minor; character `3f6692d34a22f192...` index 6 = dark. All five
   digests and values equal the grammar's test vector (P1, 112, B, minor, dark).
6. **O-2 wording. PASS.** §3 and O-2 say the evaluation writer picks each field value itself within the grammar's
   lists, and the salted sealed order (design §3.1 "Sealing", "whole pool sealed in salted order") sets only the pool
   order and picks no value. This matches §3.1 and ruling §138 O-2; no new random source is added.

## Note (minor, non-blocking)

- N-1: grammar §0's paragraph still says `f16-table-v2.md` "is staged beside this file and not yet committed", while
  the version-3 header says that stale text is gone (C5). The table is committed and its logged blob id and sha256 are
  correct, so no value or check is affected. If research fixes this wording, the grammar bytes change and need a new
  RT check before H1; leaving it is acceptable.
- O-4 noted as ruled in §136: the disclosed design-text glimpse has no effect.
