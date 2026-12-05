# RP-180 referee report: rse (research software engineering and reproducibility)

Task T015. Machine-readable twin: `review2/rse.json`. Results refer to the pinned build f30c9b8d unless stated.

## Reviewer and venue lens

A referee from JOSS, ReScience C, ACM REP or a conference artifact-evaluation committee. I know computational
reproducibility studies, FAIR research software, provenance packaging (W3C PROV, RO-Crate, BagIt), LLM-evaluation
nondeterminism and what each ACM badge requires. I judged the reproducibility statement, `artifact-manifest.json`,
the X1/X8 evidence and the one-machine limitation, and I re-ran the manifest's checksums on this checkout. I did not
run experiments.

## Claims covered

C01, C05, C09, C10, C11, C12, C14, C20 (C20 in depth; the others where they touch recording, provenance or
re-execution).

## Summary

The paper is candid about what it does not reproduce. Its record-and-replay design for X8 is the right answer to LLM
nondeterminism: the 183 plans were recorded, kept under version control and re-realised byte-identically. The
artifact itself is not yet at the level an evaluation committee would badge, and some scope statements are wrong:

1. The libm dependence is placed in one Gaussian strategy and four chaotic engines. In fact default humanisation, the
   wave contour and several engine families call `log`, `exp`, `sin`, `cos` or `pow`, so X1's generate pairs and part
   of X8 depend on the runtime library (rse-01).
2. CI already re-executes pinned-hash tests on a second machine, OS build, compiler and Qt version. The paper
   undersells this, and it is the cheapest route to the cross-machine experiment the paper only proposes (rse-02).
3. The manifest omits X8 and has a pending X4 command. It gives no toolchain versions and has no generator. Its
   outputs exist only on the authors' disk with no archival identifier (rse-03).
4. On a default Windows checkout, all 20 fixture hashes fail to verify because of line endings (rse-04).
5. The LLM-run records lack the sampling parameters and the local weights and runtime identity that C11's
   "recorded configuration" needs (rse-07).

None of these overturns a reported number. All can be fixed before submission, most of them by documentation or a
small chore.

**Manifest check I ran (this checkout, sha256):**

| Group | Matched |
|---|---|
| Inputs (briefs, analysis plan) | 2 of 2 |
| Scripts | 12 of 12 |
| Run outputs under `out/paper-exp/run1` | 11 of 11 |
| Executables | 2 of 2 |
| Fixtures | 0 of 20 (all 20 match after CRLF-to-LF normalisation) |

## Strengths

- The terms are defined: repeatability in ACM's 2016 terms and methods reproducibility in Goodman et al.'s, with
  Plesser. The claim never slides into reproduction by others, and "recorded, not reproducible" is stated for LLM
  results in C20, sec 5.1 and the conclusion.
- X8 is sound record-and-replay. Its inputs sit under `.autonomy/evidence/MG-286`: 209 tracked files, all 183 plans,
  `cells.jsonl` and `wire.jsonl`. Every plan matched its recorded hash. The MIDI export version change was reconciled
  through a versioned re-encoder rather than hidden.
- Most manifest entries verify (table above).
- An append-only deviations log names the unrecorded compiler version (18) and the unlogged analyze runs (9).
- Spend can be recomputed: `real-run-meta.json` records the price basis with its source and read date.
- C09, C10 and C11 are labelled design rationale, and their untested parts are named.

## Major objections

**rse-01 (C20-R1; sec 5.1; limitation 10; prior: answer_insufficient, systems-03). The runtime-library dependence
is far wider than stated, and it reaches X1 and X8.**

The paper says that only the Gaussian sampler (one strategy) and four chaotic engines call library transcendental
functions. It adds that whether any X1 piece used them "was not verified". At the pin:

- **Default humanisation.** Song generation humanises every non-drum track by default (`song.h:49`
  `bool humanize = true`; `song.cpp:298`). `humanize` (`rhythm_arrangement.cpp:661-671`) draws three Gaussian
  variates per note (`random.cpp:69-73`: `log`, `cos`) and computes a `std::sin` phrase arc before `lround`. The MGL
  pipeline's humanize transform does the same (`pipeline.cpp:491-499`).
- **Wave contour.** `Contour::Wave` uses `std::sin` (`melody.cpp:45`). `contour_wave` appears 25 times as an ENGINE
  in the recorded MG-286 plans that X8 replays.
- **Other engines:**
  - `groove_algorithms.cpp:105-109` draws Gaussian variates;
  - `melodic_expectation.cpp:132-136` calls `log` and `exp`;
  - `math_engines.cpp:379-387` calls `log`, `exp` and `pow`;
  - `spectral_mappings.cpp` calls `sin` and `cos`.

Binary64 elementary functions are generally not correctly rounded. Mikaitis et al. measured up to 2.4 ULP for one
library, and implementations differ (arxiv:2509.05666); version changes can lose bitwise identity (Antunes and Hill,
arxiv:2402.07530).

The risk is uneven. A single non-iterated call followed by `lround` changes a tick or velocity only within a few ULP
of a rounding boundary. Iterated chaotic maps amplify differences.

**Answer (narrow):** correct the scope sentence, keep the conclusion "same binary and runtime library", and name
X1's generate path and the X8 plans that use `contour_wave` as dependent (wording in the JSON).

**rse-02 (C20; reproducibility statement; limitation 1; Table 8; prior: answer_insufficient, stats-09). The
one-machine limitation is partly self-imposed, and the existing evidence is mis-described.**

The two environments differ in machine, OS build, compiler and Qt version:

| | CI | Study runs |
|---|---|---|
| Machine and OS | GitHub `windows-2022` runner | Windows 11, build 26300 |
| Compiler | Visual Studio 2022 | MSVC 19.51 (Visual Studio 2026) |
| Qt | 6.8.3 | 6.11.1 |

The CI file is `.github/workflows/windows-ci.yml` at the pin. A green CI therefore reproduces the pinned SMF
fingerprints of the MGL corpus on a second machine, OS build, compiler and Qt version (`test_mgl_corpus.cpp`; the
corpus uses `contour_wave`). The paper calls this "two compilers on one operating system".

The chaotic-engine unit tests cannot detect cross-runtime drift. They compare against a same-machine recomputation
with a 1e-4 tolerance (`test_dynamical_systems.cpp`). Only pinned-hash tests can detect it.

Running the X1 census and X8 measures 1-4 as a CI job, against committed reference hashes, would turn the proposed
experiment into a result. It would still be the same team: repeatability under a varied environment, not reproduction
by others.

**Answer (narrow, or measure):** describe CI accurately. Either run the census in CI or list it as the first planned
rerun.

**rse-03 (reproducibility statement; `artifact-manifest.json`; C20-R1/R4; prior: answer_insufficient, stats-05). The
artifact is not yet complete or durable.**

Conceding that "outside readers cannot yet re-execute" does not answer the question an evaluation committee asks
first: is the artifact complete and will it last? It falls short on six points:

1. **No persistent identifier.** The repository URL is withheld, the release tag is held, and the X1-X8 run outputs
   exist only in the gitignored `out/` (`.gitignore:71`).
   - About 14% of artifact URLs in SE papers were already dead (26.47% of 2014 artifacts), and general hosts are not
     archives (Timperley et al., arxiv:2008.01046).
   - FAIR4RS asks for a persistent identifier per version (F1, F1.2) and detailed provenance (R1.2)
     (doi:10.1038/s41597-022-01710-x).
   - An anonymised deposit is possible under double-blind review: a Zenodo record or Software Heritage snapshot with a
     BagIt or RO-Crate manifest (doi:10.3233/DS-210053).
2. **X8 is missing from the manifest.** Its own manifest and `x8-results.json` key 187 inputs by absolute paths on the
   authors' machine (`C:/GIT/MidiGenesis/...`).
3. **The X4 command reads "(pending)",** although X4 outputs are hashed.
4. **No toolchain versions.** There is no MSVC, Windows SDK, UCRT, CMake or Qt build provenance. Qt is found "via
   CMAKE_PREFIX_PATH, QTDIR or the default Qt installer root" with no lock.
5. **No generator.** No committed script writes `artifact-manifest.json`.
6. **Mixed path conventions:** bare names, `out/...` prefixes and backslash keys.

Version and environment smells are common in LLM-for-SE work (32.2% versioning smells; Siddiq et al., preprint,
arxiv:2512.00651).

**Answer (concede and fix):** before submission, provide:

- one manifest, generated by a committed script, that covers X1-X8 with relative paths and exact commands;
- the full toolchain versions;
- an archival deposit of the source at the pin, the scripts and the run outputs.

Otherwise, state plainly that the outputs are held only by the authors.

**rse-04 (manifest fixtures; sec 4.2; C20-R1; new). Fixture hashes fail on a default Windows checkout.**

All 20 fixture hashes are SHA-256 of the LF repository blobs. For example, `01_ignition.mgl` `de3a22ef...` equals the
hash of `git show f30c9b8d:docs/lab/ep-pilot/01_ignition.mgl`. With `core.autocrlf=true`, the Git for Windows default
and this checkout's setting, the working files have CRLF line endings. `01_ignition.mgl` has 39 CRLF lines and hashes
to `c3fe38b1...`.

`.gitattributes` pins other evidence with `-text` but not `docs/lab/ep-pilot`, `docs/lab/songs` or
`docs/lab/songs2`. `x12_run.py` (lines 64-79) compiles whatever the working tree holds and records no input hash, so
which bytes X1 and X5 compiled is unrecorded. This is harmless if the compiler ignores line endings, but an evaluator's
first checksum pass fails on 20 entries.

**Answer (concede):** add `-text` (or `eol=lf`) for these folders as a post-pin chore, record the LF convention in the
manifest, hash inputs as read, and add a deviation.

**rse-07 (C11-R2 and claim text; C01/X8 inputs; RQ11; prior: answer_insufficient, agents-05). The LLM-run records
lack decisive configuration fields.**

What the MG-286 records hold:

- `wire.jsonl` holds the model name, `max_tokens`, usage and `response_model` (`claude-opus-5-5`), but no sampling
  parameters, nor a statement that provider defaults applied.
- `real-run-meta.json` gives Qwen as `qwen/qwen3.8-27b (Q4_K_M) in LM Studio` with context 66048, but no GGUF
  checksum and no LM Studio or llama.cpp version.

What the literature shows matters:

- Angermeir et al. (ICSE 2026, arxiv:2510.25506) attempted 18 LLM-centric SE studies. Only 5 were executable, and
  none of those 5 reproduced fully. Deprecated models blocked at least four. Only a third of all studies reported
  temperature, 16% top-p/top-k, and one in four the context window.
- On GPUs the same weights vary in token probabilities even at temperature 0 (Fu et al., IEEE TC 2026,
  arxiv:2601.06118).

**Answer (concede):** say what the records hold and lack. As an engineering task, add sampling parameters, the
weights checksum and the runtime version per call for RQ11.

## Minor objections

- **rse-05 (C20-R1, X1; new).** X1 stored no output hashes for the 60 fixture compiles. `x1_pairs.jsonl` holds only
  booleans, and the `.mid` files are gitignored, so a cross-machine rerun has no committed reference for the fixture
  half. The prose half has hashes in `x2_runs.jsonl`, and X8 has its own. **Answer:** commit a hash table.
- **rse-06 (sec 5.8 and reproducibility statement; prior: answer_insufficient, ethics-03).** "Independent
  verification" was a second agent session on the same machine, build and inputs: repeatability, not independence.
  The disclosure in the AI statement does not remove the word. Agent-run reproduction is not yet a validated check:
  the best CORE-Bench agent solved 21.48% of hard tasks (arxiv:2409.11363). **Answer:** reword (JSON).
- **rse-08 (C05-R4, C20-R4, C01-R2; new).** The default record keeps hashes, usage and accepted results. For the 46
  failed MG-286 cells it keeps only an error string, which is why the Qwen failures could not be classified (the
  agents-02 concession). The default trail therefore does not support the trace-based failure classification C05
  describes, nor C20-R4's trails for failures. **Answer:** narrow; the privacy trade-off (C10-R4) is reasonable but
  should be stated.
- **rse-09 (C09-R4; new).** A CI export with a local import (or the reverse) is a cheap second-machine transfer test.
  The archive should carry its schema version and description inside the package (RO-Crate practice). **Answer:**
  narrow and plan.
- **rse-10 (C14/X7; already answered, sec 7 and deviation 9).** X6 and X7 values come from 360 unlogged analyze runs.
  The disclosure is adequate; list the step in the artifact appendix.
- **rse-11 (C10, manifest "network"; already answered, systems-07 and future work 5).** "network: none" and X8's
  `provider_calls: 0` are declarations without an egress capture. C10 already concedes this.

## Questions to the authors

1. Which presets used by the 24 briefs have non-zero humanize options? Does the X1 prose path call the Gaussian
   sampler and `std::sin` on every non-drum track?
2. Do the CI pinned-hash tests run on every push, and has CI ever failed only on a hash? If not, may CI be reported as
   a second machine, OS build, compiler and Qt version?
3. Were X1 and X5 compiled from LF or CRLF fixtures, and is the compiler insensitive to line endings?
4. Where and under which persistent identifier will the run outputs be deposited, for review and after acceptance?
5. How was `artifact-manifest.json` generated, and why does it exclude X8?
6. Which temperature and top-p did MG-286 send? Which LM Studio and llama.cpp versions and GGUF file served Qwen?

## Grade proposals

The A-D rubric is in `peer-review/claim-strength.md`.

| Claim | Proposed | Reason |
|---|---|---|
| C01 | B | Unchanged. X8 replays recorded output, which is the reproducible part. Add the missing sampling and runtime metadata (rse-07). |
| C05 | B | Unchanged as a literature claim. Note that the default record does not support trace-based failure classification (rse-08). |
| C09 | C | Design rationale. A CI-based second-machine archive round trip is the cheapest step toward a measured R4. |
| C10 | C | Unchanged. The manifest's network field is a declaration (rse-11, already answered). |
| C11 | C | Design rationale. "Recorded configuration" is incomplete without sampling parameters, weights checksum and runtime version. D while rse-07 is unanswered. |
| C12 | B | Unchanged; no objection from this lens. |
| C14 | B | Unchanged. The unlogged X7 runs are disclosed and regenerable. |
| C20 | B | B once rse-01 to rse-04 are answered; D under the rubric until then. Not A: R3 and R4 are conceded, and only the authors have re-executed. |

## Recommendation

**Major revision.** As an artifact the work would not receive "Artifacts Available": it has no persistent identifier,
and the outputs are held only by the authors. The libm scope (rse-01) and the CI description (rse-02) are factual
corrections to the main reproducibility claim. The manifest gaps (rse-03, rse-04) are cheap to close and should be
closed before submission.

## Search record

- **Spend:** 13 OpenAlex calls under `--who rse`: 11 keyword searches, 1 free lookup and 1 citing-works chase. Total
  0.0111 USD of the 0.10 cap (`review2/oa-calls.jsonl`; `oa.py --pass review2 budget`: rse 0.0111). No refusals.
- **Chase seeds** from `review2/citation-health.json` (C20, C09 and C11 counted works, already fetched, no cost):
  - Trisovic, Pimentel, Samuel, Malka, Plesser, Raff, Pineau, Raji, Dacrema, Melis, Sturm, Musgrave, mirdata, Six;
  - Chen/Zaharia/Zou, HELM, FrugalGPT, Hybrid LLM;
  - Haerder and Reuter, SHARP.

  Their newest citing works were mostly off-topic for this lens. One item looked relevant: a HAL record on a decade of
  Nix reproducibility. Its download returned an HTML page, not a PDF, so it was dropped unread.
- **Citing-works chase:** Glatard et al. 2015 (W1979051296, resolved with a free lookup), which led to Mikaitis et al.
- **Keyword searches:**
  1. artifact-evaluation retrospective (found Winter et al. 2022 and Timperley et al. 2021);
  2. artifact badges in systems conferences;
  3. LLM evaluation nondeterminism (found Fu et al.);
  4. RO-Crate;
  5. FAIR4RS;
  6. floating-point library reproducibility;
  7. LLM-for-SE reproducibility (found Angermeir et al. and Siddiq et al.);
  8. agents reproducing papers (found CORE-Bench);
  9. Collberg and Proebsting repeatability (found Antunes and Hill);
  10. MSVC deterministic builds (found Kudrjavets et al.);
  11. LLM record and replay (nothing usable).
- **Read in full** (`out/rp180/rse/`): arXiv 2510.25506, 2512.00651, 2008.01046, 2108.06503, 2409.11363, 2509.05666,
  2402.07530, 2312.13463 and 2601.06118 (abstract and key results), plus the FAIR4RS PDF from nature.com.
- **Not read:**
  - Winter et al. 2022 (ESEC/FSE) and Mirkovic et al. 2026 (ACM REP): the ACM PDF returned a bot-check page, which I
    did not bypass, and I found no arXiv copy. Not listed as candidates.
  - Collberg and Proebsting (CACM 2016): not reached.
- **Repository checks (no experiments run):**
  - SHA-256 recomputation of every `artifact-manifest.json` entry;
  - `git show f30c9b8d:` blob hashes;
  - `git grep` at the pin for transcendental calls and humanize defaults;
  - the CI workflow at the pin;
  - the MG-286 evidence files (`wire.jsonl`, `real-run-meta.json`, `cells.jsonl`).
