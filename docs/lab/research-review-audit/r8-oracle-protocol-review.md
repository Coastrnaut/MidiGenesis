# R7 review: stats and theory oracle protocols (MG-1047..1050)

Date: 2026-12-09 (EST). Reviewer: research (doc-only). Target: branch `round8/mg-1047-1050-oracles` at dc8bffd3e,
read with `git show`; nothing checked out, built or run. Status: partial. The owner moved G12 to secondary, so some
checks are marked "not done" (section 6).

## 0. Scope note

`tests/oracles/stats_methods/PROTOCOL.md` and `tests/oracles/theory/PROTOCOL.md` do **not exist** at dc8bffd3e
(`git ls-tree -r dc8bffd3e -- tests/oracles` has no `stats_methods/` or `theory/` folder). Both are planned outputs of
implement. This review therefore judges the content the specs require each protocol to hold:

- stats: MG-1047 `spec.md` FR-013(c) (l. 235), FR-016 (l. 253), `data-model.md:42-44`, `research.md` R10;
  MG-1048 `spec.md` FR-009, FR-012, FR-014 (l. 159-167).
- theory: MG-1049 `spec.md` FR-004..FR-006 (l. 204-215), `data-model.md` (Protocol file), `research.md` R1, R2, R8;
  MG-1050 `spec.md` FR-001..FR-005.

Paths below are under `specs/` at dc8bffd3e unless stated. "1047" means
`specs/1047-mg-1047-stats-oracle-independence-paired-exact/`, and so on.

Rules used: R1-R7 of `docs/lab/round8/oracle-independence.md`; the acceptance rule of
`rev10-fidelity-and-oracles.md` section 3.5 (items 5-9) and table 6.1 row O6; NS-10-1 in
`study400-exploratory-design.md` rev c (l. 92-118, 683-690).

## 1. Stats protocol (MG-1047, MG-1048)

Counts: 1 blocker, 4 majors, 4 minors.

### Blocker

**S1. The 400 USD study's methods are not in the oracle.** NS-10-1 (study400:683-690; rev10:390, 451) asks for
paired Newcombe (method 10, no continuity correction), BCa with the percentile fallback below 20 non-zero differences,
and the Hodges-Lehmann shift with its Wilcoxon-inverted interval. What the specs have:
- Paired Newcombe: absent from 1047 FR-003 (method list) and 1048 FR-001/FR-002. The headline of the study
  (study400:92-94) has no oracle.
- BCa: explicitly out (1048 spec.md:37, "Is BCa in scope? No"). The percentile fallback rule is not named anywhere.
- Hodges-Lehmann: point estimate only (1047 FR-006, l. 205). No interval.
- Pratt: present (1047 FR-004, l. 198, `zero_method: pratt`). Covered.

rev10 3.5 item 6 recommends the oracle values as primary. With S1 open, the study's first three estimates have no
independent side.
Fix: add these methods by amendment to MG-1048 or under a new id (NS-10-1's oracle part). Each needs hand goldens:
an all-ties case, 19 and 20 non-zero differences (fallback edge), and an HL [0, 0] case (rev10:451). Until then the
coverage list (S5) must name all four as "not in the oracle", and the study protocol must say the headline is
product-only.

### Majors

**S2. The Wilcoxon size limit is below the study's n.** 1047 spec.md:52 and FR-004 (l. 198) refuse more than 25
non-zero differences. The study runs exact Wilcoxon at n of 60 or more (study400:104-106, 114). The oracle would exit
5 on every study contrast.
Fix: add a second exact method for large n that differs from the product's recursion (for example, the count
distribution by direct polynomial multiplication over doubled ranks). Keep full enumeration up to 25 as a
cross-check of that method. State the new limit and its R2 case in the protocol.

**S3. No published-table anchor.** oracle-independence.md section 3 says the stats goldens come from published
tables: exact Wilcoxon critical values, a worked Holm example, an HL textbook example. 1047 FR-009 (l. 220) allows
"hand or cited table", and research R5 plans hand cases only. Hand cases written by the oracle author share the
author's misreadings. 1048 uses Holm's own example (spec US1 #1), which is good.
Fix: require at least one cited published value per method group (for example a Wilcoxon critical-value table
entry and a worked HL example from Hollander, Wolfe and Chicken 2014), with table and page in `citation`.

**S4. No rule for who rules on a divergence.** 1048 Edge Cases says "a bound outside the tolerance is a finding, never
a tolerance change". Neither spec states the classification (product defect, oracle defect, spec ambiguity) or who
applies it. rev10 3.5 items 7-8 require a mechanical classification and a dated deviation for an oracle defect.
Fix: the protocol adds a "Divergence" section: a difference is classified by the written definition; engineering
proposes the class; research rules on it; an oracle defect is fixed by a dated deviation and both sides rerun; no
tolerance is widened (R6).

**S5. The coverage list is built on the wrong census.** 1048 FR-009 (l. 159) and US3 #4 (l. 113) list the 8 MG-721
ids not in the oracle, plus BCa. The product has more methods than MG-721 has ids: `pairedRiskDifference`
(paired Newcombe), `hlExactInterval`, the percentile-bootstrap HL, `bcaCi` (rev10:390, from
`include/midigenesis/analysis/experiment_stats.h` at main). These would be silently uncovered.
Fix: build the not-in-oracle list from the product's public statistics header declarations (allowed reading, 1047
research R10), one line per function, each with a reason.

### Minors

**S6. Two-sided convention taken from a product-side case file.** 1047 spec.md:48 takes "twice the smaller tail" from
the MG-721 case `wilcoxon_signed_rank_exact.json`. That file belongs to the checked side. Fix: cite the primary
source (Hollander, Wolfe and Chicken 2014 section 3.1) in the protocol, and keep the case file only as a consistency
check.

**S7. The 1 + 1e-7 factor is cited to R documentation** (1047 spec.md:60, FR-007 l. 211). R is a second
implementation, not a primary source. Acceptable, but the protocol should label it "convention of R, secondary".

**S8. Shared oracle infrastructure must be listed.** 1047 spec.md:292 uses `tests/oracles/metric_family/json.cpp`.
The protocol's sources list should name it as shared test code (allowed under R1).

**S9. Monte Carlo SE uses an approximate density** (1048 research R3; analyze U2 accepted). Fine as declared before
any run. The protocol should state that the 0.02 x width floor is the binding term and that the formula is frozen.

### What passes

- R1: separate target, no product link or include; guard extended with header names, shared constants, protocol
  presence, each with a planted case (1047 FR-013, FR-014; `contracts/independence-rules.md`).
- R2: separate algorithm stated per method (1047 research R2 table); PCG32 for Monte Carlo (1048 FR-003).
- R3: goldens before code, sha256 manifest (1047 FR-009).
- R4: three-way parity with planted wrong product values (1048 FR-007, FR-013).
- R6: tolerance classes declared in the spec before any run (1047 FR-010; 1048 FR-004); a field without a tolerance
  is an error.
- Planted defects: tie handling, Holm step, index off by one, planted rows per group.
- Not-read list (1047 FR-016; research R10) and a read-only use of the parity test's call surface (1048 FR-012).

## 2. Theory protocol (MG-1049, MG-1050)

Counts: 0 blockers, 5 majors, 4 minors.

### Majors

**T1. R2 for key estimation is not met as written.** oracle-independence.md R2 lists "key estimation by a different,
documented profile method". 1049 research R1 says "only one practical method" for every rule. The oracle uses the same
KS Pearson procedure on the same profiles as the product. rev10:386 already rates O5 key "covered with the weaker R2
case".
Fix: either record an explicit R2 exception for `key.estimate` for research to rule on (section 5), or add a second
computation path (for example the 24 correlations computed from raw sums rather than centred vectors) as a
cross-check.

**T2. Key profiles are a shared derivation.** See section 3. Product, Python reference, product fixture generator and
oracle all take the values from one text, definitions section 12.1, which took them from open implementations, not
the 1982 or 1999 tables. R5 asks for values "written into the oracle from the cited source". The worked examples
12a-12d catch a typo or a wrong rotation, but they were computed from the same values, so they cannot catch an
upstream error.
Fix: section 5 ruling.

**T3. "Not copied from the Python file" cannot be shown.** 1049 FR-005 (l. 208-209) says the tables are typed from
the definitions, not copied from the Python file. FR-004 (l. 204) has the author port `theory_reference.py`, which
holds the same table at lines 35-41. The author will see it.
Fix: drop the claim. The protocol says the author saw the Python table, and that the check is a value-by-value
comparison with definitions section 12.1 plus the primary-source check of section 3.

**T4. No divergence ruling.** MG-1050 FR-002 states the allowed fallback (relative 1e-12 on three fields), which is
good. Neither spec says how a native-versus-Python or native-versus-product difference is classified, or who rules.
Fix: as S4.

**T5. No coverage list.** Neither theory spec lists product theory behaviour that has no oracle. Examples: the
product key parameters `bass_weight` and `final_root_boost` (definitions section 2, "product parameters", MG-736;
the oracle does the plain procedure only), the retired `as` profile (listed, 1049 FR-005), and the chord labeller that
rev10 O5 needs (rev10:209), which is not in 1049 FR-003.
Fix: add a "Not in the oracle" table to the theory protocol, one row per product function, with a reason.

### Minors

**T6. Development passages come from the product fixture generator** (1050 spec.md:191; 1049 research.md:83).
Parity compares oracle with reference, so this limits coverage, not correctness. Fix: record it as a known shared
input; the hand goldens stay the only independent anchor.

**T7. The shared-constant guard is blind to profile tables.** Profiles have at most 3 significant digits; the rule
needs 8 (1049 research R7: "Expected effect nil"). No guard can help here, because the oracle must equal the product.
Fix: say so in the protocol; rely on section 3.

**T8. The dorian golden has no stated expectation yet.** 1049 research.md:57 says "C major or D minor first". This is
fine only if the hand working is written before the code. Fix: R7 hand-check of this golden when it exists.

**T9. The port inherits all independence from the Python reference.** MG-1050 parity shows port fidelity, not
correctness. Fix: the protocol states this in one sentence and names the reference protocol's frozen file list.

### What passes

- R1: separate target, no product include or link; theory header names added to the guard, with a planted case
  (1049 FR-011).
- R3: at least 24 hand goldens, cited worked examples, written before code (1049 FR-007).
- R4: full-grid parity, 1,976 runs, manifests and frozen reference checked first (1050 FR-001..FR-005).
- R6: 4-decimal goldens at absolute 0.00005; byte parity with a predeclared fallback (1049 FR-008; 1050 FR-002).
- Planted defects: interval, rotation, voice order, cadence order; each must break a golden and disagree in parity.
- Not-read list (1049 FR-004).

## 3. Key profiles: where the values come from

| Holder | Location (dc8bffd3e; identical at main) | Stated source |
|---|---|---|
| Definitions (frozen) | `docs/lab/engineering/rounds/round6/contracts/theory-definitions.md:413-424` (table), sources l. 20-21, [OpenImpl] l. 29 | "agreed implementations; 1982 table not read" / "1999 table not read"; values from music21, Essentia, partitura |
| Product key module | `src/analysis/key_estimate.cpp:17-21` | comment "Definitions section 12.1" |
| Product fixture generator | `src/theory/fixtures_v1.cpp:3352-3355` | none at the table |
| Python reference | `scripts/experiments/theory_reference/theory_reference.py:34-41`, status l. 43 | comment "Section 12.1"; `agreed_implementations` |
| Other Python | `scripts/experiments/validity.py:325-328` | not checked |
| Native oracle (planned) | `tests/oracles/theory/` (not written) | 1049 spec.md:47, FR-005: "from the frozen definitions section 12.1" |

`git diff dc8bffd3e main` on `key_estimate.cpp` and the definitions file is empty.

Finding: **yes, the oracle and the product take the values from the same text.** Every holder cites section 12.1,
and section 12.1 itself is a transcription of open implementations. No holder cites a primary table. The 24 + 24
values agree across all holders.

Primary sources a reviewer could use (full citations; the digit-by-digit check is with the separate agent):
- Krumhansl, C. L., & Kessler, E. J. (1982). Tracing the dynamic changes in perceived tonal organization in a spatial
  representation of musical keys. *Psychological Review*, 89(4), 334-368. doi:10.1037/0033-295X.89.4.334.
- Krumhansl, C. L. (1990). *Cognitive Foundations of Musical Pitch*. New York: Oxford University Press. Chapter 4
  (the probe-tone profiles; the table number is to be confirmed by the separate agent).
- Temperley, D. (1999). What's key for key? The Krumhansl-Schmuckler key-finding algorithm reconsidered. *Music
  Perception*, 17(1), 65-100. doi:10.2307/40285812.
- Temperley, D. (2001). *The Cognition of Basic Musical Structures*. Cambridge, MA: MIT Press. Chapter 7 (key).

`docs/lab/pdf` holds none of these. The only Temperley file there is `mto-temperley2011-cadential-iv.pdf` (and its
`.txt`), on a different topic. Nothing was downloaded.

## 4. Draft ruling (for the PM and owner)

### Stats

- Option A (recommended): MG-1047/1048 proceed as scoped. NS-10-1's oracle part (paired Newcombe, BCa with the
  fixed percentile fallback, HL interval, large-n exact Wilcoxon) goes in a new id or an MG-1048 amendment before the
  400 USD study uses oracle values as primary. S3-S5 are fixed in the specs before implement.
- Option B: hold MG-1047/1048 implement until they include NS-10-1. Slower; no gain for the current scope.
- Option C: accept as is and run the study with product-only values for the headline. Not recommended: it removes
  the independent side from the study's main estimate.

### Theory and key profiles

- Option A (recommended): accept the shared derivation with disclosure. The protocol records "values from section
  12.1, itself from agreed open implementations; primary tables not read". Condition: the separate agent's
  primary-source check reports a match, or its gaps, before MG-1049 is recorded pass. T1 is recorded as an explicit
  R2 exception for `key.estimate`.
- Option B: block MG-1049 implement until the primary tables (Krumhansl 1990 or KK 1982; Temperley 1999 or 2001) are
  read by legitimate access and the oracle types the values from them. Strongest R5 compliance. Needs the owner to
  provide access.
- Option C: A now, B before the 400 USD study uses the O5 key check as an outcome. Recommended if Option A's source
  check leaves any gap.

A disagreement found by the primary-source check is a finding to report against the frozen definitions (R5), not a
reason to change the oracle alone. A change to section 12.1 needs a new definitions file and its own id.

## 5. Not done

- `mg1106-port-rules-goldens.md` and `docs/lab/paper/v2/equivalence-checklist.md` section 6.1 were not read in this
  pass; rules were taken from oracle-independence.md and rev10.
- R7's hand check of a golden sample: not done; no golden files exist at dc8bffd3e.
- The CLI contracts, tasks.md, quickstart and checklists of the four specs: not read.
- MG-1048's parity tolerance (max of 4 ULP, relative 1e-12) against `reproduction-rules.md` section 2a (rev10 3.5
  item 5): not checked.
- A review of the actual PROTOCOL.md files: due when they are written.
