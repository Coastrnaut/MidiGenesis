# Oracle-independence criteria (research note for Round 8 MG-1047..1050)

Status: research draft, 2026-12-09. Doc-only. Nothing was built, run or registered. The PASS/FAIL table in section 6
is **provisional**: it is read from the source at `dc8bffd3e` (branch `round8/mg-1047-1050-oracles`) and from the
specs there, not from a test run. The note was cut short at the owner's priority change, so the gaps in section 7 are
listed but not all are costed.

This is the "research oracle-independence criteria" named as a draft predecessor of MG-1047
(`round8/integ:docs/lab/engineering/rounds/round8/ledger-append.json`, MG-1047 `scope`) and the note owed in
`docs/lab/engineering/rounds/post-experiments-sweep.md:27`. In the Round 8 ledger draft, MG-1047..1050 belong to group
**G11** ("Round 8 wave 2, G11 independent oracles"). G12 there is release-readiness tooling (MG-1051..). The brief
called it G12. This note follows the ledger.

## 1. Sources this note builds on

- Rules R1-R7: `docs/lab/round8/oracle-independence.md:19-31`. Per-oracle notes at lines 35-37, spec needs at 41-44.
- Binding form of R1-R7 in the master plan: `docs/lab/engineering/rounds/round8/round8-master-plan.md:127` and section
  9.1 (line 273). It adds: no `core/portable_math.h`; a separate agent session that may not read the product
  function; stats must not translate `stats.py`; theory may port the independently written `theory_reference.py`;
  bootstrap needs an index-based check and a separately seeded Monte Carlo check.
- Earlier rule T1 and the shared-library ruling: `docs/lab/paper/v2/equivalence-checklist.md` section 6.1.
- Per-feature applications of R1-R7: `docs/lab/research-review-audit/rev10-round8-handoff.md:14, 89-92, 142-147,
  186-219, 246-247`; `mg1106-port-rules-goldens.md:22-40`; `rev10-fidelity-and-oracles.md:198-230, 311, 333, 393`.
- Key profile source check: `docs/lab/research-review-audit/g21d-key-profile.md` (sections 1-3).
- Mechanical guard: `cmake/OracleIndependence.cmake` and `tests/oracles/OracleIndependenceTest.cmake` at `dc8bffd3e`
  (CTest `governance.oracle_independence`, registered at `tests/oracles/CMakeLists.txt:37`).
- Planned guard extensions: `specs/1047-mg-1047-stats-oracle-independence-paired-exact/contracts/independence-rules.md`
  at `dc8bffd3e` (header-name rule, shared-constant rule, `PROTOCOL.md` authorship record, 6/6 planted cases).

This note adds testable criteria to R1-R7. It does not replace them. The R numbers are given in brackets.

## 2. Dimension A: source independence

The expected values come from somewhere other than the product.

- **A1 Derivation [R5].** Every constant, table, profile, vocabulary and critical value in an oracle is typed from a
  primary publication or a second published source. It is never copied from product source, product data files,
  product specs or product output. *Test:* each strict oracle folder has a `constants.txt` (or `PROTOCOL.md` section)
  listing every literal of 4 or more significant digits with its citation. The MG-1047 rule (b) fails a literal that
  also appears in a fixed list of product files and is not on that list.
- **A2 Shared derivations are disclosed.** Some sources are shared by design: the product and the theory oracle both
  implement the frozen definitions section 12.1 key profiles (MG-1049 spec, Clarifications: "the shared transcription
  is recorded in the protocol file as a known shared derivation"). A shared derivation is allowed only if (i) it is
  named in `PROTOCOL.md` as shared, (ii) at least one golden checks the shared values against a worked example in the
  primary source (for key profiles: the worked examples 12a-12d, and the G21d check of `g21d-key-profile.md`), and
  (iii) the paper says the oracle cannot catch an error in the shared source itself.
- **A3 Spec text is not a source for expected values.** The product spec may define the contract (inputs, output
  format). Expected numbers come from goldens (Dimension D), not from examples in the product spec, unless those were
  checked by hand against the primary source and the check is recorded.

## 3. Dimension B: algorithm independence

- **B1 Second route where one exists [R2].** The oracle uses a different computation route from the product.
  Examples: exact Wilcoxon by full enumeration against a recursion or formula; Holm by its own sort and step;
  Hodges-Lehmann by sorted Walsh averages; an eigenvalue method that is not the product's Jacobi; the bootstrap
  checked twice (same exported resample indices, exact or 1e-12; and a separately seeded generator within a Monte
  Carlo tolerance fixed before the run, master plan 9.1).
- **B2 One-route case is declared.** Where only one practical method exists (SMF parsing, closed-form metrics), the
  spec says so and cites the standard (for example SMF 1.0). The weight then moves to Dimensions C and D.
- **B3 Key estimation.** Product default is Krumhansl-Kessler with Pearson matching
  (`rev10-round8-handoff.md:186-199`). A "different documented profile method" must be neither KK-Pearson nor
  Temperley-Pearson. If no verified third profile exists in time, the weaker case applies (KK profile with a different
  match function) and the spec says so. MG-1049 at `dc8bffd3e` refuses the unverified `as` profile; the R2 case for key
  is therefore the weaker case unless the owner decides C01.
- *Test:* the spec names the R2 case (separate route / one route / weaker case) per method, and research's R7 review
  confirms it. There is no mechanical test for B. It is a review item.

## 4. Dimension C: implementation independence (code, language, authorship)

- **C1 Code [R1].** Own `mg_add_oracle_target`; standard library only, plus the oracle family's own support files and
  third-party numerical code the product does not use for the same calculation. No product library, include
  directory or header, not even `core/portable_math.h`. No generated table from the product build.
  *Test today:* `cmake/OracleIndependence.cmake:37` (product library in the link closure), `:46` (product include
  directory), `:70` (source includes a `midigenesis/` or `src/` header), `:24/:80` (empty list). The test requires
  3/3 planted cases (`OracleIndependenceTest.cmake:73`) and the registration of `mg_oracle_metric_family` and
  `mg_oracle_stats` (`:30-35`).
- **C2 Authorship [R2, R7].** The oracle is written from the protocol and the cited sources, in an agent session that
  is not given and does not open the product function. `PROTOCOL.md` records author, sources read, files not read and
  date (MG-1047 rule (c)). AI-assisted authorship is stated plainly. Product and oracle are both written by the same
  model family, so correlated mistakes are possible: the same misreading of a paper, the same convention for ties or
  zeros. This is a known limit. The mitigations are hand-computed goldens fixed before the code and planted cases
  (Dimension D), and research's review of the hand values. A session-separation claim is a record, not a proof.
- **C3 Language port, Python to C++ [R4].** A C++ port of a Python oracle keeps independence only if all of these hold:
  (i) it reuses no product code (C1); (ii) it matches the **frozen** Python oracle outputs on every D, S and P input
  and every golden, within the stated tolerance, before the Python file is removed; (iii) it reproduces the hand
  goldens on its own; (iv) a planted wrong product value is caught by both. A port of a Python file that was itself
  translated from product code (for example `stats.py` relative to `src/analysis/experiment_stats*`) is not an
  independent oracle. It is a parity reference only (master plan 9.1). The parity log and the mutation log are
  reviewed by research before the switch.

## 5. Dimension D: failure-mode coverage

- **D1 Goldens per method [R3].** At least 3 hand-computed goldens per method (one ordinary case, one boundary case,
  one case for the method's known hazard: ties, zeros, empty input, rotation, all-success). Each carries its
  provenance (published table, worked example, or hand calculation written into the file) and is pinned by sha256.
  Both product and oracle must reproduce it. Agreement between them is not enough.
- **D2 Expected values before running.** Goldens are committed before the oracle code that computes them (git order
  is the evidence), and are never derived from a first run (`rev10-round8-handoff.md:378`).
- **D3 Planted cases per failure class.** At least one planted mutation per known failure class of the method, and
  each must make at least one golden fail. Classes: tie handling, zero handling, tail or sidedness, rounding or
  boundary, orientation (profile rotation, interval off by one), wrong constant, and input refusal (invalid n or
  count refused with a named field). For the guard itself: product link, product include directory, product header
  name, shared constant, missing authorship record, empty list.
- **D4 Tolerances fixed before comparison [R6].** Exact methods match exactly. Floating methods use a tolerance named
  in the spec (same machine bit-equal; cross-runtime at most 4 ULP or relative 1e-12, master plan 9.1). Never widened
  after a failure.
- **D5 Divergence handling.** When oracle and product disagree, the run is reported as a finding. Research rules on it
  (`rev10-fidelity-and-oracles.md:311`: reported both ways, "measurement not agreed"). Neither side is edited to
  match the other without a recorded ruling that names the cited source. A tolerance or golden change after a
  failure is a new, dated amendment, not an edit.

## 6. PASS/FAIL rule and per-oracle verdicts (provisional)

**Rule.** An oracle PASSES when all hold: C1 mechanical guard lists it and is clean; A1 constants are cited; the R2
case is declared and reviewed (B); a `PROTOCOL.md` authorship record exists (C2); a port has its parity and mutation
logs (C3); D1-D4 are met for every method it checks. Any missing item is FAIL until fixed. "Not applicable" must be
stated in the spec with its reason.

Oracle targets under `tests/oracles` at `dc8bffd3e`. Note: the folders `stats_methods/` and `theory/` named in the
MG-1047 and MG-1049 specs do not exist yet at that commit.

| Oracle (target, folder) | Provisional verdict | Evidence | Missing |
|---|---|---|---|
| `mg_oracle_metric_family`, `metric_family/` | FAIL (partial) | Registered `tests/oracles/CMakeLists.txt:11`; guard requires it `OracleIndependenceTest.cmake:30`; parity 5/5 `CMakeLists.txt:47`; `oracle.metric_families` `:57` | No `PROTOCOL.md` (C2); no `constants.txt` (A1); no declared R2 case (B); no planted mutation per family (D3); goldens are product-dumped fixture data plus a Python parity baseline, not sha-pinned hand values (D1) |
| `mg_oracle_smf`, `fileformat/` | FAIL (partial) | `CMakeLists.txt:22`; parity 23/23 with 9 planted corrupt files under `fileformat/planted/` (`:65`) | Not required by name in the guard test (only by the generic scan); one-route case (SMF 1.0) not declared (B2); no `PROTOCOL.md`; hand goldens T1-T8 of `rev10-round8-handoff.md:89-92` not present |
| `mg_oracle_tempo_map`, `fileformat/` | FAIL (partial) | `CMakeLists.txt:24`; planted `tempo_mutated.json` | As smf; one planted case only (D3) |
| `mg_oracle_visual`, `fileformat/` | FAIL (partial) | `CMakeLists.txt:25`; planted `visual_*.json` (3) | As smf |
| `mg_oracle_bundle`, `fileformat/` | FAIL (partial) | `CMakeLists.txt:27` | As smf; no planted bundle case seen |
| `mg_oracle_stats`, `stats/` (MG-863) | FAIL for R1-R7; PASS for C1 | `stats/Register.cmake` (target and 18/18 parity); guard requires it `OracleIndependenceTest.cmake:34` | It is a port of the old Python oracles (`pyrandom.cpp`, `pyfmt.cpp` reproduce Python behaviour), with parity in `.autonomy/evidence/MG-863/parity.md` (not read here). No R7 review, no `PROTOCOL.md`, no sha-pinned hand goldens per method, no per-class planted cases. Fit for parity; not yet an R1-R7 oracle. MG-1047/1048 replace this role with `stats_methods/` |
| `mg_oracle_stats_methods`, `stats_methods/` (MG-1047/1048) | FAIL (not built) | Spec and contract at `dc8bffd3e`: strict folder, 6/6 planted guard cases, `PROTOCOL.md`, constants allow-list, tie and zero goldens with planted ordinal-rank defect | Code, goldens, parity log (MG-1048), bootstrap two-check, R7 review |
| `mg_oracle_theory`, `theory/` (MG-1049/1050) | FAIL (not built) | MG-1049 spec: key profiles typed from definitions 12.1 as a declared shared derivation; goldens 12a-12d; planted interval and rotation mutations; guard row (spec line 187) | Code; declared weaker R2 case for key (B3); parity with `theory_reference.py` (MG-1050); R7 review |
| Planted targets `mg_oracle_planted_link`, `mg_oracle_planted_include` | n/a (guard fixtures) | `CMakeLists.txt:30-35` | Three more planted cases due in MG-1047 |

## 7. Gaps against existing checks

1. **No mechanical check for B, C2 or D2.** Method choice, session separation and golden-before-code order are review
   items. Proposed: the R7 review record per target, plus a check that each golden file's first commit precedes the
   first commit of the oracle source.
2. **Guard blind spots in `cmake/OracleIndependence.cmake`:** link items are flagged only by the `mg_` prefix
   (`:37`), so a product alias under another name is missed; product header names reached through a local copy are
   missed until MG-1047 rule (a); compile definitions, forced includes and runtime reads of product data files are
   not checked; only the folders of listed sources are scanned, not subfolders.
3. **No shared-constant check** until MG-1047 rule (b). It covers strict folders only; `metric_family/`,
   `fileformat/` and `stats/` are outside it.
4. **No `PROTOCOL.md`** for any existing oracle. MG-1047 rule (c) applies to strict folders only.
5. **Guard test names only two real targets** (`:30-35`). A dropped fileformat target would pass silently. Proposed:
   require every target the area lists.
6. **Goldens are mostly parity baselines**, not sha-pinned hand values with provenance (D1), outside the new strict
   folders.
7. **Planted coverage per failure class** is uneven (D3): fileformat has corrupt-file cases; metric families and the
   MG-863 stats oracle have none per class.

## 8. Coverage: methods with no oracle

Not compiled in this pass (cut short). Known from the sources: the adherence rule R6-007, the R6-217 cadence checker
and the R6-138 relation table have no independent oracle (`rev10-fidelity-and-oracles.md:78-80, 123, 160`); the
continuity endpoint waits on NS-10-2 (`rev10-fidelity-and-oracles.md:452`); the third key profile `as` is refused
(MG-1049). A full list per R6-127 method and per metric is owed in the next pass.

## 9. What this note does not claim

- It does not claim any oracle above is independent today. The verdicts are provisional and unrun.
- Independence lowers the chance of a shared error. It does not remove it: a shared primary source, a shared
  misreading by the same model family, or a shared contract can still make both sides wrong in the same way.
- Agreement between product and oracle is not evidence of correctness without the goldens.
- It does not change R1-R7, any frozen record, the evidence window or any registered entry.
