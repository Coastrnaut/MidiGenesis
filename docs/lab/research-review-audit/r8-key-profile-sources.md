# R8 key-profile sources: oracle (MG-1049) and product

Date: 2026-12-09. Scope: the `kk` and `temperley` key profiles used by the planned independent theory oracle
(branch round8/mg-1047-1050-oracles, commit dc8bffd3e) and by the product (origin/main and the freeze 3190b5597).
Doc-only review. The scope was cut to about 20 minutes on the owner's priority change. Items not reached are marked
"not reached".

## 1. Where the values live in the repository

At dc8bffd3e the theory oracle has no code yet. `tests/oracles/` holds only the fileformat, metric_family, stats and
planted oracles. MG-1049 exists only as specs. Its spec (FR-005, Clarifications Q at spec.md:46-47) and research.md:17-18
say the `kk` and `temperley` tables are "typed from the definitions, section 12.1", not copied from the Python file or
the product. So the oracle's future values are, by design, the section 12.1 values below.

| copy | file:line (all at dc8bffd3e unless noted) |
|---|---|
| definitions "12.1 Profiles" (the oracle's stated source) | docs/lab/engineering/rounds/round6/contracts/theory-definitions.md:413 (heading), 419-422 (rows) |
| same table, numbered 10.1 in the eng-support copy | docs/lab/eng-support/theory-definitions/definitions.md:490 (heading), 497-500 (rows) |
| key-estimate contract | docs/lab/engineering/rounds/round6/contracts/key-estimate.md:29-30 |
| product | src/analysis/key_estimate.cpp:18-21 (identical at origin/main:18-21 and 3190b5597:18-21) |
| product, second copy | src/theory/fixtures_v1.cpp:3352-3355 |
| Python theory reference | scripts/experiments/theory_reference/theory_reference.py:36-39 |
| blind v1 reference (MG-728) | specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/blind-v1/theory_reference.py.txt:31-34 |
| validity script | scripts/experiments/validity.py:325-328 |
| test constant | tests/r6/theory/key/key_modes_check.cpp:50-51 (Temperley) |

Every copy holds the same 48 numbers. Index 0 is the tonic, then ascending semitones. Note: the section number
differs between the two definitions copies (12.1 in the round6 contract, 10.1 in eng-support). The oracle should cite
the round6 contract file and its heading, not a bare section number.

The product records its own status (key_estimate.cpp:61-73): `agreed_implementations`, "1982 table not read" (kk) and
"1999 table not read" (temperley).

## 2. Sources reached

| source | reached | what it gives |
|---|---|---|
| Krumhansl and Kessler 1982, Psychological Review 89(4):334-368, doi 10.1037/0033-295X.89.4.334 | Crossref identity only (title, journal, 89(4), 334-368, 1982 confirmed) | no table read |
| Krumhansl 1990, Cognitive Foundations of Musical Pitch (Oxford UP) | not reached (no copy in docs/lab/pdf; book) | page 30 is cited by partitura, not checked |
| Temperley 1999, Music Perception 17(1):65-100, doi 10.2307/40285812 | Crossref identity only (title, 17(1), 65-100, 1999 confirmed) | no table read |
| Temperley 2001, The Cognition of Basic Musical Structures (MIT Press) | not reached | none |
| Temperley 2007, Music and Probability (MIT Press), Table 6.1 p. 86 | not reached directly; cited by partitura | none read |
| Temperley and Marvin 2008, Music Perception | not reached | none |
| docs/lab/pdf | listed by file name only; no KK or Temperley key-profile source (only an unrelated Temperley 2011 MTO cadence paper) | none |
| music21, music21/analysis/discrete.py (GitHub master, fetched 2026-12-09) | reached | KK values; cites the Humdrum keycor page, no page or table |
| Essentia, src/algorithms/tonal/key.cpp (GitHub master, fetched 2026-12-09) | reached | "krumhansl" and "temperley" values; temperley cites Temperley 1999 pp. 65-100 |
| partitura, partitura/utils/globals.py (GitHub main, fetched 2026-12-09) | reached | KK "Cognitive Foundations of Musical Pitch pp.30"; CBMS "Music and Probability Table 6.1, pp. 86" |
| Humdrum keycor page, extras.humdrum.org/man/keycor/ | not reached (connection refused) | none |
| David Temperley's own web pages | not reached | none |
| OpenAlex, arXiv | not used (Crossref settled identity; no open full text expected) | none |

No primary table was read. The best verifiable substitute is three independent open implementations that agree, two of
which give a primary locator: partitura (Krumhansl 1990 p. 30; Temperley 2007 Table 6.1 p. 86) and Essentia (Temperley
1999).

## 3. Digit-by-digit comparison

Primary column: "not reached" for every value (see section 2). Secondary values were read from the files above on
2026-12-09 (branch heads, not pinned commits).

### 3.1 `kk` major

| idx | repo | music21 | Essentia | partitura | match |
|---|---|---|---|---|---|
| 0 | 6.35 | 6.35 | 6.35 | 6.35 | yes |
| 1 | 2.23 | 2.23 | 2.23 | 2.23 | yes |
| 2 | 3.48 | 3.48 | 3.48 | 3.48 | yes |
| 3 | 2.33 | 2.33 | 2.33 | 2.33 | yes |
| 4 | 4.38 | 4.38 | 4.38 | 4.38 | yes |
| 5 | 4.09 | 4.09 | 4.09 | 4.09 | yes |
| 6 | 2.52 | 2.52 | 2.52 | 2.52 | yes |
| 7 | 5.19 | 5.19 | 5.19 | 5.19 | yes |
| 8 | 2.39 | 2.39 | 2.39 | 2.39 | yes |
| 9 | 3.66 | 3.66 | 3.66 | 3.66 | yes |
| 10 | 2.29 | 2.29 | 2.29 | 2.29 | yes |
| 11 | 2.88 | 2.88 | 2.88 | 2.88 | yes |

### 3.2 `kk` minor

| idx | repo | music21 | Essentia | partitura | match |
|---|---|---|---|---|---|
| 0 | 6.33 | 6.33 | 6.33 | 6.33 | yes |
| 1 | 2.68 | 2.68 | 2.68 | 2.68 | yes |
| 2 | 3.52 | 3.52 | 3.52 | 3.52 | yes |
| 3 | 5.38 | 5.38 | 5.38 | 5.38 | yes |
| 4 | 2.60 | 2.60 | 2.60 | 2.60 | yes |
| 5 | 3.53 | 3.53 | 3.53 | 3.53 | yes |
| 6 | 2.54 | 2.54 | 2.54 | 2.54 | yes |
| 7 | 4.75 | 4.75 | 4.75 | 4.75 | yes |
| 8 | 3.98 | 3.98 | 3.98 | 3.98 | yes |
| 9 | 2.69 | 2.69 | 2.69 | 2.69 | yes |
| 10 | 3.34 | 3.34 | 3.34 | 3.34 | yes |
| 11 | 3.17 | 3.17 | 3.17 | 3.17 | yes |

### 3.3 `temperley` major

| idx | repo | Essentia "temperley" | partitura "cbms" | match |
|---|---|---|---|---|
| 0 | 5.0 | 5.0 | 5.0 | yes |
| 1 | 2.0 | 2.0 | 2.0 | yes |
| 2 | 3.5 | 3.5 | 3.5 | yes |
| 3 | 2.0 | 2.0 | 2.0 | yes |
| 4 | 4.5 | 4.5 | 4.5 | yes |
| 5 | 4.0 | 4.0 | 4.0 | yes |
| 6 | 2.0 | 2.0 | 2.0 | yes |
| 7 | 4.5 | 4.5 | 4.5 | yes |
| 8 | 2.0 | 2.0 | 2.0 | yes |
| 9 | 3.5 | 3.5 | 3.5 | yes |
| 10 | 1.5 | 1.5 | 1.5 | yes |
| 11 | 4.0 | 4.0 | 4.0 | yes |

### 3.4 `temperley` minor

| idx | repo | Essentia "temperley" | partitura "cbms" | match |
|---|---|---|---|---|
| 0 | 5.0 | 5.0 | 5.0 | yes |
| 1 | 2.0 | 2.0 | 2.0 | yes |
| 2 | 3.5 | 3.5 | 3.5 | yes |
| 3 | 4.5 | 4.5 | 4.5 | yes |
| 4 | 2.0 | 2.0 | 2.0 | yes |
| 5 | 4.0 | 4.0 | 4.0 | yes |
| 6 | 2.0 | 2.0 | 2.0 | yes |
| 7 | 4.5 | 4.5 | 4.5 | yes |
| 8 | 3.5 | 3.5 | 3.5 | yes |
| 9 | 2.0 | 2.0 | 2.0 | yes |
| 10 | 1.5 | 1.5 | 1.5 | yes |
| 11 | 4.0 | 4.0 | 4.0 | yes |

Result: 48 of 48 repository values match every secondary source reached. No rounding, normalisation, rotation or
ordering difference: all sources store raw values, tonic first, ascending semitones.

### 3.5 Notes

- Labels differ for the Temperley profile. Essentia calls it "temperley" and cites Temperley 1999. partitura calls the
  same 24 numbers "CBMS" (the 2001 book's title) and cites Temperley 2007 Table 6.1 p. 86. The repository labels it
  "Temperley 1999". Which printed table first held these exact numbers is not verified here.
- music21 has no table with these Temperley values. Its `TemperleyKostkaPayne` class is a different profile
  (probabilities, major tonic 0.748), and the repository does not use it.
- Side finding, not a repository issue: the Kostka-Payne minor value at index 1 differs between music21 (0.084) and
  partitura (0.048). The repository does not use Kostka-Payne. It shows that "implementations agree" is not proof: a
  transposition typo can survive in one library.
- The `as` (Albrecht-Shanahan) profile stays a GAP and is not ported by MG-1049. Not re-examined here.

## 4. Options for a research ruling

(a) Independently sourced table. The oracle cites a primary table (KK: Krumhansl 1990 p. 30 or the 1982 article;
Temperley: the 1999 article or Temperley 2007 Table 6.1 p. 86), verbatim. This is the strongest form, but no primary
table was read in this review, so it cannot be claimed now. It needs a reader with access to the book or article.

(b) Shared derivation, disclosed. The oracle keeps the section 12.1 values, typed by hand, and states that the product
and the oracle share one definitions table. The table rests on agreeing open implementations, not on a read primary
table. A transcription error in section 12.1 would then be invisible to the oracle. The oracle still checks the
rotation, Pearson, tie and argmax logic independently.

(c) Shared derivation plus an independent secondary check. As (b), and the oracle also records the three external
implementations (with file path and fetch date or commit) and the 48 values compared here, so the table is anchored
outside the repository. The primary table stays an open item until read.

Recommendation: (c). Reasons: the values match three independent libraries digit by digit; the oracle cannot honestly
claim a primary source it has not read; and stating the shared table openly is what the independence rules need.
Disclosure makes the shared input visible instead of hiding it inside "typed from the definitions". Upgrade to (a) when
someone reads Krumhansl 1990 p. 30 and Temperley 1999 (or 2007 Table 6.1).

Citation text for engineering to put in the oracle (beside the tables):

```
// Key profiles kk and temperley: transcribed by hand from
// docs/lab/engineering/rounds/round6/contracts/theory-definitions.md section 12.1 (Profiles).
// Shared input: the product (src/analysis/key_estimate.cpp) implements the same table, so this oracle does not
// independently verify the profile values; it verifies rotation, correlation, ties and argmax.
// kk: Krumhansl, C. L., & Kessler, E. J. (1982). Psychological Review 89(4), 334-368. doi:10.1037/0033-295X.89.4.334.
//     Values as reprinted in Krumhansl (1990), Cognitive Foundations of Musical Pitch, p. 30 (page per partitura;
//     not read). Cross-checked digit by digit 2026-12-09 against music21 analysis/discrete.py, Essentia
//     src/algorithms/tonal/key.cpp and partitura utils/globals.py: 24/24 equal.
// temperley: Temperley, D. (1999). Music Perception 17(1), 65-100. doi:10.2307/40285812 (per Essentia); partitura
//     gives the same values as "CBMS", Temperley (2007) Music and Probability, Table 6.1, p. 86 (not read).
//     Cross-checked 2026-12-09 against Essentia and partitura: 24/24 equal. Primary tables not read
//     (docs/lab/research-review-audit/r8-key-profile-sources.md).
```

## 5. Open items

- Read Krumhansl 1990 p. 30 (or the 1982 article's table) and Temperley 1999 or 2007 Table 6.1. Then move to (a).
- Pin the three secondary sources to commit SHAs (this review read branch heads).
- Unify the section number (12.1 in the round6 contract, 10.1 in docs/lab/eng-support) or cite by file and heading.
